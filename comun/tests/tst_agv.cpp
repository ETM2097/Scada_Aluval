#include "agvstatemachine.h"
#include "fleet.h"
#include "session.h"
#include "simulatedplant.h"

#include <QAbstractItemModelTester>
#include <QSignalSpy>
#include <QTest>

#include <algorithm>

using Agv::BasketPlace;
using Agv::CallPhase;
using Agv::LoadKind;
using Agv::State;
using Agv::Station;
using Agv::Zone;
using Event = AgvStateMachine::Event;

class TestAgv : public QObject
{
    Q_OBJECT

private slots:
    // --- Maquina de estados ---
    void machineFollowsTransportCycle()
    {
        AgvStateMachine m;
        QCOMPARE(m.state(), State::Idle);
        QVERIFY(m.handle(Event::Dispatch));       QCOMPARE(m.state(), State::Moving);
        QVERIFY(m.handle(Event::ArriveToLoad));   QCOMPARE(m.state(), State::Loading);
        QVERIFY(m.handle(Event::LoadDone));       QCOMPARE(m.state(), State::Ready);
        QVERIFY(m.handle(Event::Dispatch));       QCOMPARE(m.state(), State::Moving);
        QVERIFY(m.handle(Event::ArriveToUnload)); QCOMPARE(m.state(), State::Unloading);
        QVERIFY(m.handle(Event::UnloadDone));     QCOMPARE(m.state(), State::Idle);
    }

    void machineRejectsInvalidEvents()
    {
        AgvStateMachine m;
        for (Event e : {Event::Arrive, Event::LoadDone, Event::UnloadDone, Event::ChargeDone,
                        Event::ObstacleDetected, Event::ObstacleCleared, Event::FaultRepaired}) {
            QVERIFY(!m.handle(e));
            QCOMPARE(m.state(), State::Idle);
        }
        m.handle(Event::Dispatch);
        m.handle(Event::ArriveToLoad);
        QVERIFY(!m.handle(Event::Dispatch)); // No se puede mover mientras lo cargan
        QCOMPARE(m.state(), State::Loading);
    }

    void faultDuringObstacleReturnsToObstacle()
    {
        AgvStateMachine m;
        m.handle(Event::Dispatch);
        QVERIFY(m.handle(Event::ObstacleDetected));
        QVERIFY(m.handle(Event::FaultDetected));
        QCOMPARE(m.baseState(), State::Moving);
        QVERIFY(!m.handle(Event::ObstacleCleared)); // Averiado: no arranca
        QVERIFY(m.handle(Event::FaultRepaired));
        QCOMPARE(m.state(), State::Blocked);
        QVERIFY(m.handle(Event::ObstacleCleared));
        QCOMPARE(m.state(), State::Moving);
    }

    // --- Simulador ---
    void fullCycleFromStorageToEmptyBaskets()
    {
        SimulatedPlant p;
        p.requestCall(Station::Storage);
        const int id = p.callStatus(Station::Storage).agvId;
        QVERIFY(id > 0);
        QCOMPARE(p.status(id).state, State::Moving);
        QCOMPARE(p.status(id).destination, Zone::StorageLoad);

        QVERIFY(runUntil(p, id, State::Loading));
        QCOMPARE(p.callStatus(Station::Storage).phase, CallPhase::AwaitingLoad);
        p.advance(600);
        QCOMPARE(p.status(id).state, State::Loading); // No sale sin los bultos

        finishLoad(p, Station::Storage); // Sale solo hacia la cola de lacado
        QCOMPARE(p.status(id).load.kind, LoadKind::FullBasket);
        QCOMPARE(p.status(id).destination, Zone::LacquerQueue);
        QVERIFY(runUntil(p, id, State::Ready));
        QCOMPARE(p.status(id).zone, Zone::LacquerQueue);

        p.requestCall(Station::Lacquer);
        QVERIFY(runUntil(p, id, State::Unloading));
        QVERIFY(runUntil(p, id, State::Ready));
        QCOMPARE(p.status(id).load.kind, LoadKind::EmptyBasket);

        p.requestCall(Station::Lacquer);
        QCOMPARE(p.status(id).destination, Zone::EmptyBaskets);
        QVERIFY(runUntil(p, id, State::Unloading));
        QVERIFY(runUntil(p, id, State::Idle));
        QCOMPARE(p.status(id).load.kind, LoadKind::None);
        p.advance(300);
        QCOMPARE(p.status(id).zone, Zone::Parking); // Deja libre la zona
    }

    void etaMatchesRealArrival()
    {
        SimulatedPlant p;
        p.requestCall(Station::Oven);
        const int id = p.callStatus(Station::Oven).agvId;
        const double eta = p.status(id).etaSeconds;
        double elapsed = 0;
        while (p.status(id).state == State::Moving && elapsed < 1000) {
            p.advance(0.1);
            elapsed += 0.1;
        }
        QVERIFY2(qAbs(elapsed - eta) < 1.0, qPrintable(QString("%1 / %2").arg(elapsed).arg(eta)));
    }

    void secondPressWhileOnTheWayIsRejected()
    {
        SimulatedPlant p;
        QSignalSpy rejected(&p, &AgvBackend::commandRejected);
        p.requestCall(Station::Oven);
        QCOMPARE(rejected.count(), 0);
        p.requestCall(Station::Oven);
        QCOMPARE(rejected.count(), 1);
        int moving = 0;
        for (int id = 1; id <= 3; ++id)
            moving += p.status(id).state == State::Moving;
        QCOMPARE(moving, 1);
    }

    void callWaitsForFreeAgv()
    {
        SimulatedPlant p;
        for (int id = 1; id <= 3; ++id)
            p.setBattery(id, 10); // Ninguno tiene bateria para un servicio
        p.requestCall(Station::Oven);
        QCOMPARE(p.callStatus(Station::Oven).phase, CallPhase::Pending);
        p.setBattery(2, 90);
        p.advance(1);
        QCOMPARE(p.callStatus(Station::Oven).phase, CallPhase::OnWay);
        QCOMPARE(p.callStatus(Station::Oven).agvId, 2);
    }

    void occupiedDestinationKeepsAgvInPlace()
    {
        SimulatedPlant p;
        QSignalSpy occupied(&p, &AgvBackend::zoneOccupied);
        p.requestCall(Station::Oven);
        const int first = p.callStatus(Station::Oven).agvId;
        QVERIFY(runUntil(p, first, State::Loading));
        finishLoad(p, Station::Oven);
        p.setObstacle(first, true); // Bloqueado de camino a la descarga
        p.requestCall(Station::Oven);
        const int second = p.callStatus(Station::Oven).agvId;
        QVERIFY(second != first);
        QVERIFY(runUntil(p, second, State::Loading));
        finishLoad(p, Station::Oven);
        QCOMPARE(occupied.count(), 1);
        QCOMPARE(p.callStatus(Station::Oven).phase, CallPhase::ReadyToSend);
        p.requestCall(Station::Oven); // Sigue ocupada
        QCOMPARE(occupied.count(), 2);
        QCOMPARE(p.status(second).state, State::Ready);
        QCOMPARE(p.status(second).zone, Zone::OvenLoad);

        p.setObstacle(first, false);
        p.requestResume(first);
        QVERIFY(runUntil(p, first, State::Unloading));
        p.requestStore(first, p.stock().firstFreeSlot());
        QVERIFY(runUntil(p, first, State::Idle));
        p.advance(30);
        p.requestCall(Station::Oven); // Ahora si
        QCOMPARE(p.status(second).destination, Zone::OvenUnload);
    }

    void obstacleStopsUntilRemovedAndConfirmed()
    {
        SimulatedPlant p;
        QSignalSpy rejected(&p, &AgvBackend::commandRejected);
        p.requestCall(Station::Oven);
        const int id = p.callStatus(Station::Oven).agvId;
        p.advance(5);
        p.setObstacle(id, true);
        p.advance(1);
        QCOMPARE(p.status(id).state, State::Blocked);
        const double remaining = p.status(id).remainingMeters;

        p.requestResume(id); // Sigue el obstaculo
        QCOMPARE(rejected.count(), 1);
        p.setObstacle(id, false);
        p.advance(10);
        QCOMPARE(p.status(id).state, State::Blocked); // No arranca solo
        QCOMPARE(p.status(id).remainingMeters, remaining);

        p.requestResume(id);
        p.advance(1);
        QCOMPARE(p.status(id).state, State::Moving);
        QVERIFY(p.status(id).remainingMeters < remaining);
    }

    void chargeWaitsUntilTransportEnds()
    {
        SimulatedPlant p;
        p.requestCall(Station::Oven);
        const int id = p.callStatus(Station::Oven).agvId;
        p.advance(2);
        p.requestCharge(id);
        QCOMPARE(p.status(id).state, State::Moving);
        QVERIFY(p.status(id).chargeRequested);
        QVERIFY(runUntil(p, id, State::Loading));
        finishLoad(p, Station::Oven);
        QVERIFY(runUntil(p, id, State::Unloading));
        p.requestStore(id, p.stock().firstFreeSlot());
        QVERIFY(runUntil(p, id, State::GoingToCharge));
        QCOMPARE(p.status(id).load.kind, LoadKind::None);
        QVERIFY(runUntil(p, id, State::Charging));
        const double before = p.status(id).battery;
        p.advance(10);
        QVERIFY(p.status(id).battery > before);
    }

    void ordersToUnreachableAgvAreRejected()
    {
        SimulatedPlant p;
        QSignalSpy rejected(&p, &AgvBackend::commandRejected);
        p.setCommunicationLost(1, true);
        p.requestCharge(1);
        p.requestResume(1);
        QCOMPARE(rejected.count(), 2);
        QVERIFY(!p.status(1).chargeRequested);

        p.requestCall(Station::Oven);
        const int id = p.callStatus(Station::Oven).agvId;
        QVERIFY(id != 1); // No se asignan llamadas a un AGV sin comunicacion
        QVERIFY(runUntil(p, id, State::Loading));
        p.setCommunicationLost(id, true);
        finishLoad(p, Station::Oven);
        QCOMPARE(rejected.count(), 3);
        QCOMPARE(p.status(id).state, State::Loading);
    }

    void emptyBatteryIsAFault()
    {
        SimulatedPlant p;
        p.setBattery(1, 0.001);
        p.advance(5);
        QCOMPARE(p.status(1).state, State::Fault);
        p.setFault(1, false);
        QCOMPARE(p.status(1).state, State::Fault); // Sin bateria no se puede reparar
    }

    void lacquerScreenGetsBasketsFromAutomaticStorage()
    {
        SimulatedPlant p;
        p.setAutomatic({Station::Storage});
        p.requestCall(Station::Lacquer);
        QCOMPARE(p.callStatus(Station::Lacquer).phase, CallPhase::Pending);
        for (int i = 0; i < 600 && p.callStatus(Station::Lacquer).phase != CallPhase::ReadyToSend; ++i)
            p.advance(1);
        QCOMPARE(p.callStatus(Station::Lacquer).phase, CallPhase::ReadyToSend);
    }

    // Un dia de trabajo sin incidencias: no se bloquea y nunca hay dos AGV donde solo cabe uno
    void longRunStaysConsistent_data()
    {
        QTest::addColumn<QList<Station>>("stations");
        QList<Station> order{Station::Oven, Station::Storage, Station::Lacquer};
        do {
            QTest::addRow("%d%d%d", int(order[0]), int(order[1]), int(order[2])) << order;
        } while (std::next_permutation(order.begin(), order.end()));
    }

    void longRunStaysConsistent()
    {
        QFETCH(QList<Station>, stations);
        SimulatedPlant p(QDateTime(QDate(2026, 12, 1), QTime(6, 0)));
        p.setAutomatic(stations);
        int unloads = 0;
        CallPhase last = CallPhase::Free;
        for (int s = 0; s < 8 * 3600; ++s) {
            p.advance(1);
            const CallPhase now = p.callStatus(Station::Lacquer).phase;
            unloads += now == CallPhase::ReadyToSend && last != now;
            last = now;
            for (int a = 1; a <= 3; ++a) {
                QVERIFY(p.status(a).state != State::Fault);
                for (int b = a + 1; b <= 3; ++b) {
                    const auto x = p.status(a), y = p.status(b);
                    if (x.destination != Zone::None || y.destination != Zone::None)
                        continue;
                    if (x.zone == y.zone)
                        QVERIFY(x.zone == Zone::Parking || x.zone == Zone::LacquerQueue
                                || x.zone == Zone::ChargingDock);
                }
            }
        }
        qInfo("Cestas descargadas en 8 h simuladas: %d", unloads);
        QVERIFY(unloads > 50);

        // Los contadores por hora, los pedidos y los traslados cuentan lo mismo
        int baskets = 0, profiles = 0, done = 0;
        for (const HourStatus &h : p.hours()) {
            baskets += h.basketsUnloaded;
            profiles += h.profilesUnloaded;
            done += h.ordersDone;
        }
        QCOMPARE(baskets, unloads);
        QVERIFY(p.hours().size() >= 8);
        int delivered = 0, doneOrders = 0;
        for (const OrderStatus &o : p.stock().orders()) {
            doneOrders += o.state == Agv::OrderState::Done;
            for (const OrderLine &l : o.lines) {
                delivered += l.delivered;
                QVERIFY(l.delivered <= l.sent && l.sent <= l.profiles);
            }
        }
        QCOMPARE(delivered, profiles);
        QCOMPARE(doneOrders, done);
        QVERIFY(done > 20);
        for (const TransferStatus &t : p.transfers())
            QVERIFY(!t.end.isValid() || t.end > t.start);
    }

    // --- Pedidos y cestas ---
    void loadNeedsProfiles()
    {
        SimulatedPlant p;
        QSignalSpy rejected(&p, &AgvBackend::commandRejected);
        const int basket = p.stock().firstAt(BasketPlace::Oven)->id;
        p.requestFinishLoad(Station::Oven, basket, 10); // No hay ningun AGV
        QCOMPARE(rejected.count(), 1);

        p.requestCall(Station::Oven);
        const int id = p.callStatus(Station::Oven).agvId;
        QVERIFY(runUntil(p, id, State::Loading));
        const int stored = p.stock().firstAt(BasketPlace::Storage)->id;
        p.requestFinishLoad(Station::Oven, basket, 0);
        p.requestFinishLoad(Station::Oven, basket, SimulatedStock::BasketCapacity + 1);
        p.requestFinishLoad(Station::Oven, stored, 10);
        p.requestFinishLoad(Station::Oven, 999, 10);
        QCOMPARE(rejected.count(), 5);
        QCOMPARE(p.status(id).state, State::Loading);

        p.requestFinishLoad(Station::Oven, basket, 10);
        QCOMPARE(rejected.count(), 5);
        QCOMPARE(p.status(id).load.profiles, 10);
        p.requestFinishLoad(Station::Oven, basket, 20); // Ya no se puede cambiar
        QCOMPARE(rejected.count(), 6);
        QCOMPARE(p.stock().find(basket)->profiles, 10);
    }

    void operatorConfirmsTheSlotWhenStoring()
    {
        SimulatedPlant p;
        QSignalSpy rejected(&p, &AgvBackend::commandRejected);
        const int basket = p.stock().firstAt(BasketPlace::Oven)->id;
        const QString slot = p.stock().firstFreeSlot();
        const QString taken = p.stock().firstAt(BasketPlace::Storage)->slot;
        p.requestCall(Station::Oven);
        const int id = p.callStatus(Station::Oven).agvId;
        QVERIFY(runUntil(p, id, State::Loading));
        p.requestStore(id, slot); // Todavia no ha llegado al almacen
        QCOMPARE(rejected.count(), 1);
        finishLoad(p, Station::Oven);
        QVERIFY(p.stock().find(basket)->slot.isEmpty()); // Aun no tiene ubicacion

        QVERIFY(runUntil(p, id, State::Unloading));
        p.advance(60); // Por mucho que tarde, no se guarda sola
        QCOMPARE(p.status(id).state, State::Unloading);
        QCOMPARE(p.stock().find(basket)->place, BasketPlace::OnAgv);
        QCOMPARE(p.callStatus(Station::Oven).phase, CallPhase::AwaitingStore);
        QCOMPARE(p.callStatus(Station::Oven).agvId, id);

        p.requestStore(id, taken);   // Ocupada
        p.requestStore(id, "Z9");    // No existe
        p.requestStore(id, {});
        QCOMPARE(rejected.count(), 4);
        QCOMPARE(p.stock().find(basket)->place, BasketPlace::OnAgv);

        p.requestStore(id, slot);
        QCOMPARE(rejected.count(), 4);
        QCOMPARE(p.stock().find(basket)->place, BasketPlace::Storage);
        QCOMPARE(p.stock().find(basket)->slot, slot);
        QCOMPARE(p.status(id).state, State::Idle);
        QCOMPARE(p.status(id).load.kind, LoadKind::None);
        QCOMPARE(p.callStatus(Station::Oven).phase, CallPhase::Free);
        p.requestStore(id, p.stock().firstFreeSlot()); // Ya no tiene nada que guardar
        QCOMPARE(rejected.count(), 5);
    }

    void stoppedAgvCannotFinishLoad()
    {
        SimulatedPlant p;
        QSignalSpy rejected(&p, &AgvBackend::commandRejected);
        p.requestCall(Station::Storage);
        const int id = p.callStatus(Station::Storage).agvId;
        QVERIFY(runUntil(p, id, State::Loading));
        p.setFault(id, true);
        finishLoad(p, Station::Storage);
        QCOMPARE(rejected.count(), 1);
        QCOMPARE(p.stock().firstAt(BasketPlace::Storage)->id, 1); // La cesta no se ha movido
        p.setFault(id, false);
        finishLoad(p, Station::Storage);
        QCOMPARE(rejected.count(), 1);
        QCOMPARE(p.status(id).load.basketId, 1);
    }

    void orderAdvancesWhenLacquerUnloads()
    {
        SimulatedPlant p;
        const auto line = [&] { return p.stock().orders().first().lines.first(); };
        QCOMPARE(p.stock().orders().first().state, Agv::OrderState::Waiting);
        p.requestCall(Station::Storage);
        const int id = p.callStatus(Station::Storage).agvId;
        QVERIFY(runUntil(p, id, State::Loading));
        finishLoad(p, Station::Storage);
        QCOMPARE(p.stock().orders().first().state, Agv::OrderState::InProgress);
        QCOMPARE(line().sent, 60);
        QCOMPARE(line().delivered, 0);
        QVERIFY(runUntil(p, id, State::Ready));
        p.requestCall(Station::Lacquer);
        QVERIFY(runUntil(p, id, State::Unloading));
        QCOMPARE(p.hours().last().waits, 1);
        QVERIFY(p.hours().last().waitSeconds > 10);
        QVERIFY(runUntil(p, id, State::Ready));
        QCOMPARE(line().delivered, 60);
        p.requestCall(Station::Lacquer);
        QVERIFY(runUntil(p, id, State::Idle));
        QVERIFY(!p.stock().find(1)); // La cesta vacia sale de la lista

        // Almacen - cola, cola - lacado y lacado - cestas vacias
        QCOMPARE(p.transfers().size(), 3);
        QCOMPARE(p.transfers().first().from, Zone::StorageLoad);
        QCOMPARE(p.transfers().first().to, Zone::LacquerQueue);
        for (const TransferStatus &t : p.transfers())
            QVERIFY(t.end.isValid());
    }

    void missingProfilesAreProducedAgain()
    {
        SimulatedStock s(QDate(2026, 12, 1));
        s.load(1, 1, 45, true); // Se esperaban 60
        int produced = 0;
        for (int i = 0; i < 50 && !produced; ++i) {
            const BasketStatus b = *s.firstAt(BasketPlace::Oven);
            if (b.orderId == 1)
                produced = b.profiles;
            s.load(b.id, 1, b.profiles, false);
            s.store(b.id, s.firstFreeSlot());
            s.remove(b.orderId == 1 ? 0 : b.id);
        }
        QCOMPARE(produced, 15);
    }

    void callWithNothingToLoadIsRejected()
    {
        SimulatedPlant p;
        p.setAutomatic({Station::Storage, Station::Lacquer});
        for (int i = 0; i < 7200 && p.stock().firstAt(BasketPlace::Storage); ++i)
            p.advance(1);
        QVERIFY(!p.stock().firstAt(BasketPlace::Storage));
        p.setAutomatic({});
        p.advance(300);
        QSignalSpy rejected(&p, &AgvBackend::commandRejected);
        p.requestCall(Station::Storage);
        QCOMPARE(rejected.count(), 1);
        QCOMPARE(p.callStatus(Station::Storage).phase, CallPhase::Free);
    }

    void newDayStartsFromZero()
    {
        SimulatedPlant p(QDateTime(QDate(2026, 12, 1), QTime(20, 0)));
        p.setAutomatic({Station::Oven, Station::Storage, Station::Lacquer});
        p.advance(3.9 * 3600);
        QVERIFY(p.transfers().size() > 50);
        p.advance(0.2 * 3600);
        QCOMPARE(p.now().date(), QDate(2026, 12, 2));
        QCOMPARE(p.hours().first().hour.date(), QDate(2026, 12, 2));
        QVERIFY(p.transfers().size() < 20);
        for (const TransferStatus &t : p.transfers())
            QVERIFY(!t.end.isValid() || t.end.date() == QDate(2026, 12, 2));
    }

    void recordModelChangesOnlyWhatIsNeeded()
    {
        RecordModel m({"k", "v"});
        QAbstractItemModelTester tester(&m, QAbstractItemModelTester::FailureReportingMode::QtTest);
        const auto rows = [](const QList<int> &keys, int v = 0) {
            QList<QVariantMap> list;
            for (int k : keys)
                list.append({{"k", k}, {"v", v}});
            return list;
        };
        for (const QList<int> &keys : QList<QList<int>>{{1, 2, 3}, {2, 3, 4}, {4, 2, 3}, {5, 4, 3, 2, 1}, {3}, {}, {1, 2}}) {
            m.setRows(rows(keys));
            QCOMPARE(m.rows(), rows(keys));
        }
        QSignalSpy changed(&m, &QAbstractItemModel::dataChanged);
        m.setRows(rows({1, 2}));
        QCOMPARE(changed.count(), 0);
        m.setRows(rows({1, 2}, 7));
        QCOMPARE(changed.count(), 2);
    }

    void screensFollowTheStock()
    {
        Fleet fleet;
        auto *plant = new SimulatedPlant;
        fleet.setBackend(plant);
        Production *prod = fleet.production();
        QCOMPARE(prod->storedBaskets()->count(), 5);
        QCOMPARE(prod->ovenBaskets()->count(), 1);
        QCOMPARE(prod->storageSlots()->count(), 10);
        QCOMPARE(prod->currentOrder().value("number").toString(), QString("#0001"));
        // Los datos de la memoria: empresa y fecha del pedido #0002
        const QVariantMap second = prod->orders()->rows().at(1);
        QCOMPARE(second.value("company").toString(), QString("Carpintería metálica Félix S.L."));
        QCOMPARE(second.value("date").toString(), QString("01/12/2026"));

        fleet.storage()->press();
        const int id = plant->callStatus(Station::Storage).agvId;
        QVERIFY(runUntil(*plant, id, State::Loading));
        fleet.sendToCharge(99);
        plant->setObstacle(id, false); // Fuerza una publicacion
        QVERIFY(fleet.storage()->awaitingLoad());
        fleet.storage()->finishLoad(1, 58);
        QVERIFY(!fleet.storage()->awaitingLoad());
        QCOMPARE(prod->storedBaskets()->count(), 4);
        QCOMPARE(prod->basketsLoaded(), 1);
        QCOMPARE(prod->transfers()->count(), 1);
        const QVariantMap line = prod->orders()->rows().first().value("lines").toList().first().toMap();
        QCOMPARE(line.value("status").toString(), QString("AGV #%1").arg(id));
    }

    // --- Modelos y alarmas ---
    void obstacleAlarmLifecycle()
    {
        Fleet fleet;
        auto *plant = new SimulatedPlant;
        plant->setBattery(3, 80);
        fleet.setBackend(plant);
        QCOMPARE(fleet.alarms()->count(), 0);

        fleet.oven()->press();
        const int id = plant->callStatus(Station::Oven).agvId;
        plant->setObstacle(id, true);
        plant->advance(0.2);
        fleet.sendToCharge(99); // No existe: no pasa nada
        plant->setObstacle(id, true); // Fuerza una publicacion
        QCOMPARE(fleet.alarms()->count(), 1);
        const QString key = QString("obstaculo-%1").arg(id);
        const Alarm alarm = fleet.alarms()->get(key);
        QVERIFY(!alarm.cause.isEmpty() && !alarm.action.isEmpty() && !alarm.location.isEmpty());
        QVERIFY(!fleet.routeIsClear(id));

        fleet.acknowledge(key); // Reconocida pero sin resolver: se queda
        QCOMPARE(fleet.alarms()->count(), 1);
        plant->setObstacle(id, false);
        QVERIFY(fleet.routeIsClear(id));
        fleet.resume(id);
        QCOMPARE(fleet.alarms()->count(), 0);
    }

    void alarmSolvedButNotAcknowledgedStays()
    {
        AlarmRegister r;
        Alarm a;
        a.key = "x";
        QVERIFY(r.raise(a));
        QVERIFY(!r.raise(a));
        QCOMPARE(r.alarms().size(), 1);
        QVERIFY(r.clear("x"));
        QCOMPARE(r.alarms().size(), 1);
        QVERIFY(r.acknowledge("x"));
        QCOMPARE(r.alarms().size(), 0);
        QVERIFY(!r.acknowledge("x")); // Ya la ha atendido otro terminal
    }

    void onlyFaultsNeedATechnician()
    {
        SimulatedPlant p;
        p.setFault(1, true);
        p.setBattery(1, 10);
        AlarmRegister r;
        r.updateAgv(p.status(1), true, p.now());
        r.updateAgv(p.status(2), false, p.now());
        QCOMPARE(r.alarms().size(), 3);
        for (const Alarm &a : r.alarms())
            QCOMPARE(a.technicianOnly, a.key == "averia-1");
    }

    void alarmsAreSortedByPriority()
    {
        AlarmModel m;
        QList<Alarm> alarms;
        for (auto p : {Alarm::Warning, Alarm::Critical, Alarm::High}) {
            Alarm a;
            a.key = QString::number(p);
            a.priority = p;
            alarms.append(a);
        }
        m.setAlarms(alarms);
        for (int i = 0; i < 3; ++i)
            QCOMPARE(m.data(m.index(i), AlarmModel::PriorityRole).toInt(), i);

        // Un cambio de estado no rehace la lista, y quitar una solo quita su fila
        QSignalSpy inserted(&m, &QAbstractItemModel::rowsInserted);
        QSignalSpy removed(&m, &QAbstractItemModel::rowsRemoved);
        QSignalSpy changed(&m, &QAbstractItemModel::dataChanged);
        alarms[0].acknowledged = true;
        m.setAlarms(alarms);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(removed.count(), 0);
        alarms.removeAt(1); // La critica
        m.setAlarms(alarms);
        QCOMPARE(removed.count(), 1);
        QCOMPARE(inserted.count(), 0);
        QCOMPARE(m.highestPriority(), int(Alarm::High));
    }

    void lostCommunicationRaisesAlarmInTime()
    {
        Fleet fleet;
        auto *plant = new SimulatedPlant;
        plant->setBattery(3, 80);
        fleet.setBackend(plant);
        plant->setCommunicationLost(2, true);
        QElapsedTimer t;
        t.start();
        QTRY_COMPARE_WITH_TIMEOUT(fleet.alarms()->count(), 1, 3000);
        QVERIFY2(t.elapsed() < 2000, qPrintable(QString::number(t.elapsed()))); // RNF-05
        const QModelIndex row = fleet.agvs()->index(1);
        QCOMPARE(row.data(AgvModel::StateTextRole).toString(), QString("Sin conexión"));
        QCOMPARE(row.data(AgvModel::BatteryTextRole).toString(), QString("--"));
        plant->setCommunicationLost(2, false);
        QVERIFY(row.data(AgvModel::OnlineRole).toBool());
    }

    void loginNeedsTheRightPin()
    {
        Session s;
        QVERIFY(!s.loggedIn());
        QVERIFY(!s.login(0, "0000"));
        QVERIFY(!s.login(0, ""));
        QVERIFY(!s.login(7, "1111"));
        QVERIFY(!s.login(-1, "1111"));
        QVERIFY(!s.loggedIn());
        QVERIFY(s.login(1, "2222"));
        QCOMPARE(s.role(), Session::Technician);
        QVERIFY(s.isTechnician());
        QVERIFY(s.login(0, "1111"));
        QVERIFY(!s.isTechnician());
        QVERIFY(s.login(2, "3333"));
        QVERIFY(s.isTechnician());
        s.logout();
        QVERIFY(!s.loggedIn());
        QCOMPARE(s.role(), Session::None);
    }

private:
    // Carga la siguiente cesta con los bultos previstos
    static void finishLoad(SimulatedPlant &p, Station station)
    {
        const bool oven = station == Station::Oven;
        const BasketStatus b = *p.stock().firstAt(oven ? BasketPlace::Oven : BasketPlace::Storage);
        p.requestFinishLoad(station, b.id, b.profiles);
    }

    // Avanza hasta que el AGV llega a un estado nuevo igual a "state"
    static bool runUntil(SimulatedPlant &p, int id, State state)
    {
        const State start = p.status(id).state;
        bool changed = start != state;
        for (int i = 0; i < 6000; ++i) {
            p.advance(0.1);
            const State now = p.status(id).state;
            changed = changed || now != start;
            if (changed && now == state)
                return true;
        }
        return false;
    }
};

QTEST_GUILESS_MAIN(TestAgv)
#include "tst_agv.moc"
