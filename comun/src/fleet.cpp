#include "fleet.h"

using Agv::Station;
using Agv::Zone;

namespace {
// La alarma debe salir en menos de 2 s (RNF-05)
constexpr qint64 ConnectionTimeout = 1500; // ms
constexpr int WatchdogPeriod = 250;        // ms
}

Fleet::Fleet(QObject *parent)
    : QObject(parent)
    , m_oven(Station::Oven, QStringLiteral("LLAMAR AGV A HORNO"), QStringLiteral("MANDAR A DESCARGA"))
    , m_storage(Station::Storage, QStringLiteral("LLAMAR AGV A ALMACÉN"), QStringLiteral("MANDAR A LACADO"))
    , m_lacquer(Station::Lacquer, QStringLiteral("LLAMAR AGV"), QStringLiteral("RETIRAR CESTA VACÍA"))
{
    m_watchdog.setInterval(WatchdogPeriod);
    connect(&m_watchdog, &QTimer::timeout, this, [this] {
        m_agvs.checkConnections(ConnectionTimeout);
        emit nowChanged();
    });
}

void Fleet::setBackend(AgvBackend *backend)
{
    Q_ASSERT(!m_backend);
    m_backend = backend;
    backend->setParent(this);

    connect(backend, &AgvBackend::agvUpdated, &m_agvs, &AgvModel::update);
    connect(backend, &AgvBackend::agvLost, &m_agvs, &AgvModel::setOffline);
    connect(backend, &AgvBackend::commandRejected, this, &Fleet::message);
    connect(backend, &AgvBackend::callUpdated, this, [this](Station station, const CallStatus &status) {
        for (CallPoint *point : {&m_oven, &m_storage, &m_lacquer}) {
            if (point->station() == station)
                point->update(status);
        }
    });
    connect(backend, &AgvBackend::zoneOccupied, this, [this](Zone zone) {
        Alarm alarm;
        alarm.key = QStringLiteral("zona-%1").arg(int(zone));
        alarm.priority = Alarm::Warning;
        alarm.title = QStringLiteral("Zona de destino ocupada");
        alarm.cause = QStringLiteral("Ya hay un AGV en la zona o de camino a ella");
        alarm.location = Agv::zoneText(zone);
        alarm.action = QStringLiteral("Esperar a que quede libre y volver a pulsar");
        setOwnAlarm(true, alarm);
        setOwnAlarm(false, alarm); // Es un aviso puntual: queda hasta que se reconozca
    });
    for (CallPoint *point : {&m_oven, &m_storage, &m_lacquer}) {
        connect(point, &CallPoint::pressed, backend, &AgvBackend::requestCall);
        connect(point, &CallPoint::loadFinished, backend, &AgvBackend::requestFinishLoad);
        connect(point, &CallPoint::storeConfirmed, backend, &AgvBackend::requestStore);
    }
    connect(backend, &AgvBackend::stockUpdated, &m_production, &Production::updateStock);
    connect(backend, &AgvBackend::ordersUpdated, &m_production, &Production::updateOrders);
    connect(backend, &AgvBackend::transfersUpdated, &m_production, &Production::updateTransfers);
    connect(backend, &AgvBackend::hoursUpdated, &m_production, &Production::updateHours);

    connect(backend, &AgvBackend::alarmsUpdated, this, [this](const QList<Alarm> &alarms) {
        m_plantAlarms = alarms;
        showAlarms();
    });
    connect(backend, &AgvBackend::connectionChanged, this, &Fleet::updateConnection);

    emit simulationChanged();
    m_watchdog.start();
    backend->start();
    for (CallPoint *point : {&m_oven, &m_storage, &m_lacquer})
        point->setConnected(backend->isConnected());
    // Conectarse lleva un momento: solo es una alarma si no lo consigue a tiempo
    QTimer::singleShot(ConnectionTimeout, this, &Fleet::updateConnection);
}

void Fleet::sendToCharge(int agvId)
{
    if (m_backend)
        m_backend->requestCharge(agvId);
}

void Fleet::resume(int agvId)
{
    if (m_backend)
        m_backend->requestResume(agvId);
}

bool Fleet::routeIsClear(int agvId) const
{
    const AgvStatus *status = m_agvs.find(agvId);
    return status && m_agvs.isOnline(agvId) && !status->obstacleDetected;
}

void Fleet::acknowledge(const QString &key)
{
    if (m_ownAlarms.contains(key)) {
        m_ownAlarms.acknowledge(key);
        showAlarms();
    } else if (m_backend) {
        m_backend->requestAcknowledge(key); // Se quita cuando la planta devuelve la lista nueva
    }
}

void Fleet::setOwnAlarm(bool present, Alarm alarm)
{
    alarm.time = now();
    if (present)
        m_ownAlarms.raise(alarm);
    else
        m_ownAlarms.clear(alarm.key);
    showAlarms();
}

void Fleet::showAlarms()
{
    m_alarms.setAlarms(m_plantAlarms + m_ownAlarms.alarms());
}

void Fleet::updateConnection()
{
    const bool connected = m_backend->isConnected();
    for (CallPoint *point : {&m_oven, &m_storage, &m_lacquer})
        point->setConnected(connected);

    Alarm alarm;
    alarm.key = QStringLiteral("servidor");
    alarm.priority = Alarm::Critical;
    alarm.title = QStringLiteral("Sin conexión con el servidor");
    alarm.cause = QStringLiteral("La pantalla no recibe datos: lo que muestra puede no ser actual");
    alarm.location = QStringLiteral("Sistema de control");
    alarm.action = QStringLiteral("Comprobar la red y que el servidor está en marcha");
    setOwnAlarm(!connected, alarm);

    if (!connected)
        m_agvs.checkConnections(0); // No se sabe nada de ningun AGV
}
