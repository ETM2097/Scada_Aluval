#include "simulatedplant.h"

#include <QtMath>

#include <algorithm>
#include <limits>

using Agv::BasketPlace;
using Agv::CallPhase;
using Agv::LoadKind;
using Agv::State;
using Agv::Station;
using Agv::Zone;
using Event = AgvStateMachine::Event;

namespace {
// Valores supuestos, a ajustar con los de la planta. Con esta velocidad el trayecto
// almacen - lacado tarda unos 80 s.
constexpr double Speed = 0.8;          // m/s
constexpr double DistanceToCorridor = 10.0; // m. Todas las rutas pasan por el pasillo central
constexpr double LoadTime = 15.0;      // s que tarda en cargar el operario simulado
constexpr double UnloadTime = 15.0;    // s
constexpr double LacquerUnloadTime = 30.0; // s
constexpr double MovingDrain = 0.04;   // %/s
constexpr double IdleDrain = 0.002;    // %/s
constexpr double ChargeRate = 0.5;     // %/s
// Un ciclo completo mas la vuelta al cargador gasta casi un 20 %: con menos de esto no se
// acepta un servicio nuevo, para no quedarse sin bateria a mitad
constexpr double MinBatteryForService = 20.0;  // %
constexpr double MinBatteryToLeaveDock = 50.0; // %
constexpr double AutomaticWait = 5.0;  // s que tarda el operario simulado en pulsar
constexpr double MaxStep = 0.1;        // s
constexpr int PublishPeriod = 500;     // ms
constexpr double MaxTick = 2.0;        // s
constexpr Station AllStations[] = {Station::Oven, Station::Storage, Station::Lacquer};

bool isTravelling(State state)
{
    return state == State::Moving || state == State::GoingToCharge;
}

// Zonas donde solo cabe un AGV
bool isExclusive(Zone zone)
{
    return zone != Zone::LacquerQueue && zone != Zone::ChargingDock && zone != Zone::Parking;
}
}

SimulatedPlant::SimulatedPlant(const QDateTime &startTime, QObject *parent)
    : AgvBackend(parent)
    , m_stock(startTime.date())
    , m_startTime(startTime)
    , m_today(startTime.date())
{
    const double batteries[] = {75.0, 53.0, 24.0};
    for (int i = 0; i < 3; ++i) {
        Vehicle v;
        v.id = i + 1;
        v.battery = batteries[i];
        m_vehicles.append(v);
    }

    m_timer.setInterval(PublishPeriod);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        // Con el tiempo real transcurrido, para no desviarse del reloj. El tope evita un
        // salto enorme si el equipo ha estado suspendido
        advance(qMin(m_sinceLastTick.restart() / 1000.0, MaxTick) * m_speedFactor);
        publish();
    });
}

void SimulatedPlant::start()
{
    publish();
    m_sinceLastTick.start();
    m_timer.start();
}

QDateTime SimulatedPlant::now() const
{
    return m_startTime.addMSecs(qRound64(m_elapsed * 1000.0));
}

void SimulatedPlant::setSpeedFactor(double factor)
{
    if (factor <= 0.0 || qFuzzyCompare(factor, m_speedFactor))
        return;
    m_speedFactor = factor;
    emit speedFactorChanged();
}

void SimulatedPlant::setAutomatic(const QList<Station> &stations)
{
    m_automatic = stations;
    emit automaticChanged();
}

QVariantList SimulatedPlant::automaticStations() const
{
    QVariantList list;
    for (Station station : m_automatic)
        list.append(int(station));
    return list;
}

void SimulatedPlant::toggleAutomatic(Station station)
{
    QList<Station> stations = m_automatic;
    if (!stations.removeOne(station))
        stations.append(station);
    setAutomatic(stations);
}

// --- Distancias ---

// Metros de un extremo del pasillo central a la zona
double SimulatedPlant::zonePosition(Zone zone)
{
    switch (zone) {
    case Zone::OvenLoad:      return 0.0;
    case Zone::OvenUnload:    return 25.0;
    case Zone::Parking:       return 25.0;
    case Zone::StorageLoad:   return 45.0;
    case Zone::ChargingDock:  return 55.0;
    case Zone::LacquerQueue:  return 90.0;
    case Zone::LacquerUnload: return 110.0;
    case Zone::EmptyBaskets:  return 110.0;
    case Zone::None:          break;
    }
    return 0.0;
}

double SimulatedPlant::routeLength(Zone from, Zone to)
{
    if (from == to)
        return 0.0;
    return DistanceToCorridor + qAbs(zonePosition(from) - zonePosition(to)) + DistanceToCorridor;
}

// --- Consultas ---

SimulatedPlant::Vehicle *SimulatedPlant::vehicle(int agvId)
{
    return const_cast<Vehicle *>(std::as_const(*this).vehicle(agvId));
}

const SimulatedPlant::Vehicle *SimulatedPlant::vehicle(int agvId) const
{
    for (const Vehicle &v : m_vehicles) {
        if (v.id == agvId)
            return &v;
    }
    return nullptr;
}

bool SimulatedPlant::isAt(const Vehicle &v, Zone zone)
{
    return v.destination == Zone::None && v.zone == zone;
}

bool SimulatedPlant::awaitsStore(const Vehicle &v)
{
    return isAt(v, Zone::OvenUnload) && v.machine.baseState() == State::Unloading
           && v.load.kind == LoadKind::FullBasket;
}

bool SimulatedPlant::isReserved(Zone zone) const
{
    return isExclusive(zone) && std::any_of(m_vehicles.begin(), m_vehicles.end(), [&](const Vehicle &v) {
        return v.destination == zone || isAt(v, zone);
    });
}

AgvStatus SimulatedPlant::statusOf(const Vehicle &v) const
{
    AgvStatus s;
    s.id = v.id;
    s.state = v.machine.state();
    s.battery = v.battery;
    s.load = v.load;
    s.zone = v.zone;
    s.destination = v.destination;
    s.obstacleDetected = v.obstacle;
    s.chargeRequested = v.chargeRequested;
    s.faultCause = v.faultCause;

    if (v.destination != Zone::None)
        s.remainingMeters = v.distance - v.travelled;
    if (isTravelling(s.state))
        s.etaSeconds = s.remainingMeters / Speed;
    else if (s.state == State::Unloading && !awaitsStore(v)) // Si no, depende del operario
        s.etaSeconds = v.workLeft;
    else if (s.state == State::Charging)
        s.etaSeconds = (100.0 - v.battery) / ChargeRate;
    return s;
}

AgvStatus SimulatedPlant::status(int agvId) const
{
    const Vehicle *v = vehicle(agvId);
    return v ? statusOf(*v) : AgvStatus{};
}

CallStatus SimulatedPlant::callStatus(Station station) const
{
    const Zone zone = Agv::stationZone(station);
    CallStatus call;
    if (station == Station::Oven) {
        // El operario de la grua tiene que dejar la cesta en el almacen antes que nada
        for (const Vehicle &v : m_vehicles) {
            if (awaitsStore(v)) {
                const State state = v.machine.state();
                call.phase = CallPhase::AwaitingStore;
                call.agvId = v.id;
                call.stopped = state == State::Blocked || state == State::Fault;
                return call;
            }
        }
    }
    for (const Vehicle &v : m_vehicles) {
        const bool here = isAt(v, zone);
        if (!here && v.destination != zone)
            continue;
        const AgvStatus s = statusOf(v);
        call.agvId = v.id;
        call.etaSeconds = s.etaSeconds;
        call.stopped = s.state == State::Blocked || s.state == State::Fault;
        if (!here)
            call.phase = CallPhase::OnWay;
        else if (v.machine.baseState() == State::Ready)
            call.phase = CallPhase::ReadyToSend;
        else if (v.machine.baseState() == State::Loading)
            call.phase = CallPhase::AwaitingLoad;
        else
            call.phase = CallPhase::Working;
        return call;
    }
    if (m_pending.contains(station))
        call.phase = CallPhase::Pending;
    return call;
}

// --- Ordenes ---

bool SimulatedPlant::rejectIfUnreachable(const Vehicle &v)
{
    if (v.communicationLost)
        emit commandRejected(QStringLiteral("El AGV #%1 no tiene comunicación").arg(v.id));
    return v.communicationLost;
}

void SimulatedPlant::call(Station station)
{
    m_pending.append(station);
    if (station == Station::Lacquer)
        m_lacquerCalled = now();
}

// Un AGV no debe ir a una zona donde no podra cargar nada
QString SimulatedPlant::reasonNotToCall(Station station) const
{
    if (station == Station::Storage && !m_stock.firstAt(BasketPlace::Storage))
        return QStringLiteral("No hay ninguna cesta en el almacén");
    if (station == Station::Oven && m_stock.freeSlots() <= m_stock.onTheWayToStorage())
        return QStringLiteral("El almacén está lleno: no hay dónde dejar la cesta del horno");
    if (station == Station::Oven && !m_stock.firstAt(BasketPlace::Oven))
        return QStringLiteral("No hay ninguna cesta a la salida del horno");
    return {};
}

void SimulatedPlant::requestCall(Station station)
{
    const CallStatus call = callStatus(station);
    switch (call.phase) {
    case CallPhase::Free: {
        const QString reason = reasonNotToCall(station);
        if (reason.isEmpty()) {
            this->call(station);
            assignPendingCalls();
        } else {
            emit commandRejected(reason);
        }
        break;
    }
    case CallPhase::AwaitingLoad:
        emit commandRejected(QStringLiteral("Falta introducir los bultos y finalizar la carga"));
        break;
    case CallPhase::Pending:
        emit commandRejected(QStringLiteral("La llamada ya está hecha: esperando un AGV libre"));
        break;
    case CallPhase::OnWay:
        emit commandRejected(QStringLiteral("El AGV #%1 ya está en camino").arg(call.agvId));
        break;
    case CallPhase::Working:
        emit commandRejected(QStringLiteral("El AGV #%1 todavía no ha terminado").arg(call.agvId));
        break;
    case CallPhase::ReadyToSend: {
        const Zone target = Agv::nextZone(station);
        if (rejectIfUnreachable(*vehicle(call.agvId)))
            break;
        if (isReserved(target))
            emit zoneOccupied(target);
        else if (!dispatch(*vehicle(call.agvId), target))
            emit commandRejected(QStringLiteral("El AGV #%1 no puede moverse").arg(call.agvId));
        break;
    }
    }
    publish();
}

void SimulatedPlant::requestFinishLoad(Station station, int basketId, int profiles)
{
    const CallStatus call = callStatus(station);
    const BasketStatus *basket = m_stock.find(basketId);
    const bool fromOven = station == Station::Oven;

    if (call.phase != CallPhase::AwaitingLoad) {
        emit commandRejected(QStringLiteral("No hay ningún AGV cargando en la zona"));
    } else if (Vehicle *v = vehicle(call.agvId); !rejectIfUnreachable(*v)) {
        if (call.stopped)
            emit commandRejected(QStringLiteral("El AGV #%1 está detenido: ver alarmas").arg(v->id));
        else if (!basket || basket->place != (fromOven ? BasketPlace::Oven : BasketPlace::Storage))
            emit commandRejected(QStringLiteral("Esa cesta ya no está en la zona"));
        else if (profiles < 1 || profiles > SimulatedStock::BasketCapacity)
            emit commandRejected(QStringLiteral("Los bultos deben estar entre 1 y %1")
                                     .arg(SimulatedStock::BasketCapacity));
        else
            finishLoad(*v, station, basketId, profiles);
    }
    publish();
}

// El operario deja la cesta en una ubicacion del almacen y confirma cual es
void SimulatedPlant::requestStore(int agvId, const QString &slot)
{
    Vehicle *v = vehicle(agvId);
    if (!v || !awaitsStore(*v)) {
        emit commandRejected(QStringLiteral("No hay ninguna cesta del horno que guardar"));
    } else if (!rejectIfUnreachable(*v)) {
        const State state = v->machine.state();
        if (state == State::Blocked || state == State::Fault)
            emit commandRejected(QStringLiteral("El AGV #%1 está detenido: ver alarmas").arg(v->id));
        else if (!m_stock.isFreeSlot(slot))
            emit commandRejected(QStringLiteral("La ubicación %1 no está libre").arg(slot));
        else
            finishStore(*v, slot);
    }
    publish();
}

void SimulatedPlant::finishStore(Vehicle &v, const QString &slot)
{
    m_stock.store(v.load.basketId, slot);
    v.load = {};
    v.machine.handle(Event::UnloadDone);
    m_recordsChanged = true;
}

// Los datos ya estan comprobados. Si la zona de destino esta ocupada, el AGV se queda
// cargado y en espera
bool SimulatedPlant::finishLoad(Vehicle &v, Station station, int basketId, int profiles)
{
    if (!v.machine.handle(Event::LoadDone))
        return false;
    m_stock.load(basketId, v.id, profiles, station == Station::Storage);
    v.load = {LoadKind::FullBasket, basketId, profiles, m_stock.find(basketId)->product};
    ++currentHour().basketsLoaded;
    m_recordsChanged = true;

    const Zone target = Agv::nextZone(station);
    if (isReserved(target))
        emit zoneOccupied(target);
    else
        dispatch(v, target);
    return true;
}

void SimulatedPlant::requestCharge(int agvId)
{
    Vehicle *v = vehicle(agvId);
    if (!v || rejectIfUnreachable(*v))
        return;
    const State state = v->machine.baseState();
    if (state == State::Charging || state == State::GoingToCharge) {
        emit commandRejected(QStringLiteral("El AGV #%1 ya está en recarga").arg(agvId));
        return;
    }
    // Si esta ocupado ira cuando termine el traslado
    v->chargeRequested = true;
    publish();
}

void SimulatedPlant::requestResume(int agvId)
{
    Vehicle *v = vehicle(agvId);
    if (!v || rejectIfUnreachable(*v))
        return;
    if (v->obstacle)
        emit commandRejected(QStringLiteral("El AGV #%1 sigue detectando el obstáculo").arg(agvId));
    else if (!v->machine.handle(Event::ObstacleCleared))
        emit commandRejected(QStringLiteral("El AGV #%1 no está detenido por un obstáculo").arg(agvId));
    publish();
}

void SimulatedPlant::requestAcknowledge(const QString &alarmKey)
{
    m_alarmsChanged |= m_alarms.acknowledge(alarmKey); // Si ya no esta, la ha atendido otro terminal
    publish();
}

// --- Incidencias ---

void SimulatedPlant::setObstacle(int agvId, bool present)
{
    if (Vehicle *v = vehicle(agvId)) {
        v->obstacle = present;
        publish();
    }
}

void SimulatedPlant::setFault(int agvId, bool present)
{
    Vehicle *v = vehicle(agvId);
    if (!v)
        return;
    if (present && v->machine.handle(Event::FaultDetected))
        v->faultCause = QStringLiteral("Fallo de un motor");
    else if (!present && v->battery > 0.0 && v->machine.handle(Event::FaultRepaired))
        v->faultCause.clear();
    publish();
}

void SimulatedPlant::setCommunicationLost(int agvId, bool lost)
{
    if (Vehicle *v = vehicle(agvId)) {
        v->communicationLost = lost;
        publish();
    }
}

bool SimulatedPlant::communicationLost(int agvId) const
{
    const Vehicle *v = vehicle(agvId);
    return v && v->communicationLost;
}

void SimulatedPlant::setBattery(int agvId, double percent)
{
    if (Vehicle *v = vehicle(agvId)) {
        v->battery = qBound(0.0, percent, 100.0);
        publish();
    }
}

// --- Simulacion ---

HourStatus &SimulatedPlant::currentHour()
{
    const QDateTime time = now();
    const QDateTime hour(time.date(), QTime(time.time().hour(), 0));
    if (m_hours.isEmpty() || m_hours.last().hour != hour) {
        HourStatus h;
        h.hour = hour;
        m_hours.append(h);
        m_recordsChanged = true;
    }
    return m_hours.last();
}

// Los pedidos, traslados y contadores son los de hoy: a medianoche se empieza de cero
void SimulatedPlant::startNewDay()
{
    m_today = now().date();
    m_stock.startDay(m_today);
    m_transfers.removeIf([](const TransferStatus &t) { return t.end.isValid(); });
    m_hours.clear();
    m_recordsChanged = true;
}

void SimulatedPlant::advance(double seconds)
{
    // A pasos cortos para que el resultado no dependa de la velocidad elegida
    while (seconds > 1e-9) {
        const double dt = qMin(seconds, MaxStep);
        step(dt);
        seconds -= dt;
    }
    if (now().date() != m_today)
        startNewDay();
    currentHour(); // Que no falte ninguna hora en las graficas, aunque no pase nada
}

void SimulatedPlant::step(double dt)
{
    m_elapsed += dt;
    for (Vehicle &v : m_vehicles)
        stepVehicle(v, dt);
    runAutomaticStations();
    assignPendingCalls();
}

void SimulatedPlant::stepVehicle(Vehicle &v, double dt)
{
    if (v.obstacle)
        v.machine.handle(Event::ObstacleDetected); // Se ignora si no esta en marcha

    const State state = v.machine.state();
    if (state == State::Charging) {
        v.battery = qMin(100.0, v.battery + ChargeRate * dt);
    } else {
        v.battery = qMax(0.0, v.battery - (isTravelling(state) ? MovingDrain : IdleDrain) * dt);
        if (v.battery <= 0.0 && v.machine.handle(Event::FaultDetected)) {
            v.faultCause = QStringLiteral("Batería agotada");
            return;
        }
    }

    v.waited = state == State::Ready ? v.waited + dt : 0.0;

    switch (state) {
    case State::Moving:
    case State::GoingToCharge:
        v.travelled += Speed * dt;
        if (v.travelled >= v.distance)
            arrive(v);
        break;
    case State::Loading:
        v.workLeft = qMax(0.0, v.workLeft - dt); // Termina con finishLoad()
        break;
    case State::Unloading:
        v.workLeft -= dt;
        if (awaitsStore(v)) {
            v.workLeft = qMax(0.0, v.workLeft); // Termina con requestStore()
        } else if (v.workLeft <= 0.0) {
            const AgvLoad unloaded = v.load;
            v.load = {};
            if (v.zone == Zone::LacquerUnload) {
                v.load.kind = LoadKind::EmptyBasket;
                v.load.basketId = unloaded.basketId;
                v.machine.handle(Event::ProfilesRemoved);
                HourStatus &hour = currentHour();
                ++hour.basketsUnloaded;
                hour.profilesUnloaded += unloaded.profiles;
                hour.ordersDone += m_stock.deliver(unloaded.basketId);
            } else {
                v.machine.handle(Event::UnloadDone);
                m_stock.remove(unloaded.basketId);
            }
            m_recordsChanged = true;
        }
        break;
    case State::Charging:
        if (v.battery >= 100.0) {
            v.machine.handle(Event::ChargeDone);
            dispatch(v, Zone::Parking);
        }
        break;
    case State::Idle:
        if (v.chargeRequested)
            dispatch(v, Zone::ChargingDock);
        else if (v.zone != Zone::Parking)
            dispatch(v, Zone::Parking); // Deja libre la zona de descarga
        break;
    case State::Ready:
    case State::Blocked:
    case State::Fault:
    case State::Offline:
        break;
    }
}

bool SimulatedPlant::dispatch(Vehicle &v, Zone destination)
{
    const bool toCharge = destination == Zone::ChargingDock;
    if (!v.machine.handle(toCharge ? Event::DispatchToCharge : Event::Dispatch))
        return false;
    if (toCharge)
        v.chargeRequested = false;
    v.destination = destination;
    v.distance = routeLength(v.zone, destination);
    v.travelled = 0.0;
    if (v.load.kind != LoadKind::None) {
        TransferStatus t;
        t.id = ++m_lastTransfer;
        t.basketId = v.load.basketId;
        t.agvId = v.id;
        t.from = v.zone;
        t.to = destination;
        t.start = now();
        m_transfers.append(t);
        m_recordsChanged = true;
    }
    return true;
}

void SimulatedPlant::arrive(Vehicle &v)
{
    v.zone = v.destination;
    v.destination = Zone::None;
    v.distance = v.travelled = 0.0;

    for (TransferStatus &t : m_transfers) {
        if (t.agvId == v.id && !t.end.isValid()) {
            t.end = now();
            m_recordsChanged = true;
        }
    }
    if (v.zone == Zone::LacquerUnload && m_lacquerCalled.isValid()) {
        HourStatus &hour = currentHour();
        ++hour.waits;
        hour.waitSeconds += m_lacquerCalled.msecsTo(now()) / 1000.0;
        m_lacquerCalled = {};
        m_recordsChanged = true;
    }

    switch (v.zone) {
    case Zone::OvenLoad:
    case Zone::StorageLoad:
        v.workLeft = LoadTime;
        v.machine.handle(Event::ArriveToLoad);
        break;
    case Zone::OvenUnload:
    case Zone::EmptyBaskets:
        v.workLeft = UnloadTime;
        v.machine.handle(Event::ArriveToUnload);
        break;
    case Zone::LacquerUnload:
        v.workLeft = LacquerUnloadTime;
        v.machine.handle(Event::ArriveToUnload);
        break;
    case Zone::LacquerQueue:
        v.machine.handle(Event::ArriveAndHold);
        break;
    case Zone::ChargingDock:
    case Zone::Parking:
    case Zone::None:
        v.machine.handle(Event::Arrive);
        break;
    }
}

SimulatedPlant::Vehicle *SimulatedPlant::candidateFor(Station station)
{
    Vehicle *best = nullptr;

    if (station == Station::Lacquer) {
        // El primero que llego a la cola
        for (Vehicle &v : m_vehicles) {
            if (isAt(v, Zone::LacquerQueue) && v.machine.state() == State::Ready && !v.communicationLost
                && (!best || v.waited > best->waited))
                best = &v;
        }
        return best;
    }

    // El AGV libre mas cercano con bateria suficiente
    double bestDistance = std::numeric_limits<double>::max();
    for (Vehicle &v : m_vehicles) {
        const State state = v.machine.state();
        const bool available = (state == State::Idle && !v.chargeRequested && v.battery >= MinBatteryForService)
                               || (state == State::Charging && v.battery >= MinBatteryToLeaveDock);
        const double distance = routeLength(v.zone, Agv::stationZone(station));
        if (available && !v.communicationLost && distance < bestDistance) {
            best = &v;
            bestDistance = distance;
        }
    }
    return best;
}

void SimulatedPlant::assignPendingCalls()
{
    const QList<Station> pending = m_pending;
    for (Station station : pending) {
        const Zone zone = Agv::stationZone(station);
        if (isReserved(zone))
            continue;
        Vehicle *v = candidateFor(station);
        if (v && dispatch(*v, zone))
            m_pending.removeOne(station);
    }
}

void SimulatedPlant::runAutomaticStations()
{
    for (Station station : std::as_const(m_automatic)) {
        const CallStatus call = callStatus(station);
        if (call.phase == CallPhase::Free) {
            // El almacen no manda mas cestas si ya hay dos de camino o en la cola
            const auto queued = std::count_if(m_vehicles.begin(), m_vehicles.end(), [](const Vehicle &v) {
                return v.destination == Zone::LacquerQueue || isAt(v, Zone::LacquerQueue);
            });
            if ((station == Station::Lacquer ? queued > 0 : queued < 2) && reasonNotToCall(station).isEmpty())
                this->call(station);
        } else if (call.phase == CallPhase::AwaitingLoad && !call.stopped) {
            Vehicle *v = vehicle(call.agvId);
            const bool fromOven = station == Station::Oven;
            const BasketStatus *basket = m_stock.firstAt(fromOven ? BasketPlace::Oven : BasketPlace::Storage);
            if (basket && !v->communicationLost && v->workLeft <= 0.0 && !isReserved(Agv::nextZone(station)))
                finishLoad(*v, station, basket->id, basket->profiles);
        } else if (call.phase == CallPhase::AwaitingStore && !call.stopped) {
            Vehicle *v = vehicle(call.agvId);
            const QString slot = m_stock.firstFreeSlot();
            if (!slot.isEmpty() && !v->communicationLost && v->workLeft <= 0.0)
                finishStore(*v, slot);
        } else if (call.phase == CallPhase::ReadyToSend && !call.stopped) {
            Vehicle *v = vehicle(call.agvId);
            if (!v->communicationLost && v->waited >= AutomaticWait && !isReserved(Agv::nextZone(station)))
                dispatch(*v, Agv::nextZone(station));
        }
    }

    // El operador de la grua es quien manda los AGV a recargar
    if (m_automatic.contains(Station::Storage)) {
        for (Vehicle &v : m_vehicles) {
            const State state = v.machine.baseState();
            if (v.battery < MinBatteryForService && state != State::Charging && state != State::GoingToCharge)
                v.chargeRequested = true;
        }
    }
}

void SimulatedPlant::publish()
{
    for (const Vehicle &v : std::as_const(m_vehicles)) {
        const AgvStatus status = statusOf(v);
        if (!v.communicationLost)
            emit agvUpdated(status);
        else
            emit agvLost(v.id);
        m_alarmsChanged |= m_alarms.updateAgv(status, !v.communicationLost, now());
    }
    if (m_alarmsChanged) {
        m_alarmsChanged = false;
        emit alarmsUpdated(m_alarms.alarms());
    }
    for (Station station : AllStations)
        emit callUpdated(station, callStatus(station));

    if (m_recordsChanged) {
        m_recordsChanged = false;
        emit stockUpdated(m_stock.status());
        emit ordersUpdated(m_stock.orders());
        emit transfersUpdated(m_transfers);
        emit hoursUpdated(m_hours);
    }
    emit published();
}
