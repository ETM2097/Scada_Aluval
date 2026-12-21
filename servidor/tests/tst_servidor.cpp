#include "fleet.h"
#include "networkbackend.h"
#include "networkprotocol.h"
#include "plantserver.h"
#include "simulatedplant.h"

#include <QElapsedTimer>
#include <QSignalSpy>
#include <QTcpSocket>
#include <QTest>

using Agv::CallPhase;
using Agv::State;
using Agv::Station;

namespace {
constexpr quint16 Port = 48511;
const QString Host = QStringLiteral("127.0.0.1");

// Planta y servidor, como en el programa servidor
struct Server
{
    Server()
        : server(&plant, Port, false)
    {
        started = server.start();
        plant.start();
    }
    SimulatedPlant plant;
    PlantServer server;
    bool started = false;
};

// Una pantalla conectada al servidor
struct Screen
{
    Screen() { fleet.setBackend(new NetworkBackend(Host, Port)); }
    QVariant agv(int id, int role) { return fleet.agvs()->index(id - 1).data(role); }
    Fleet fleet;
};
}

class TestServidor : public QObject
{
    Q_OBJECT

private slots:
    void protocolKeepsEverything()
    {
        SimulatedPlant p(QDateTime(QDate(2026, 12, 1), QTime(6, 0)));
        p.setAutomatic({Station::Oven, Station::Storage, Station::Lacquer});
        p.advance(3000);
        for (int id = 1; id <= 3; ++id) {
            const QJsonObject agv = Protocol::toJson(p.status(id), true);
            QCOMPARE(Protocol::toJson(Protocol::agvFromJson(Protocol::decode(Protocol::encode(agv))), true), agv);
        }
        for (Station s : {Station::Oven, Station::Storage, Station::Lacquer}) {
            const QJsonObject call = Protocol::toJson(p.callStatus(s));
            QCOMPARE(Protocol::toJson(Protocol::callFromJson(call)), call);
        }
        QVERIFY(p.transfers().size() > 10);
        const QJsonValue stock = Protocol::toJson(p.stock().status());
        const QJsonValue orders = Protocol::toJson(p.stock().orders());
        const QJsonValue transfers = Protocol::toJson(p.transfers());
        const QJsonValue hours = Protocol::toJson(p.hours());
        QCOMPARE(Protocol::toJson(Protocol::stockFromJson(stock)), stock);
        QCOMPARE(Protocol::toJson(Protocol::ordersFromJson(orders)), orders);
        QCOMPARE(Protocol::toJson(Protocol::transfersFromJson(transfers)), transfers);
        QCOMPARE(Protocol::toJson(Protocol::hoursFromJson(hours)), hours);
        p.setFault(1, true);
        AlarmRegister alarms;
        for (int id = 1; id <= 3; ++id)
            alarms.updateAgv(p.status(id), id != 2, p.now());
        QVERIFY(alarms.alarms().size() >= 2);
        QCOMPARE(Protocol::alarmsFromJson(Protocol::toJson(alarms.alarms())), alarms.alarms());
        QCOMPARE(Protocol::transfersFromJson(transfers).last().start, p.transfers().last().start);
    }

    void screensShareTheSamePlant()
    {
        Server s;
        QVERIFY(s.started);
        Screen crane, lacquer;
        QTRY_COMPARE(crane.fleet.agvs()->rowCount(), 3);
        QTRY_COMPARE(lacquer.fleet.agvs()->rowCount(), 3);
        QTRY_COMPARE(s.server.clients(), 2);
        QCOMPARE(crane.fleet.alarms()->count(), 0);
        QCOMPARE(crane.fleet.production()->storedBaskets()->count(), 5);
        QCOMPARE(crane.fleet.production()->currentOrder().value("company").toString(), QString("Ventanas Sergio S.A."));
        QVERIFY(qAbs(crane.fleet.now().msecsTo(s.plant.now())) < 1500);

        // La grua carga una cesta y lacado la ve llegar a su cola
        crane.fleet.storage()->press();
        QTRY_VERIFY(s.plant.callStatus(Station::Storage).agvId > 0);
        const int id = s.plant.callStatus(Station::Storage).agvId;
        s.plant.advance(60);
        QTRY_VERIFY(crane.fleet.storage()->awaitingLoad());
        crane.fleet.storage()->finishLoad(1, 58);
        QTRY_VERIFY(!crane.fleet.storage()->awaitingLoad());
        QTRY_COMPARE(lacquer.agv(id, AgvModel::StateTextRole).toString(), QString("Transportando"));
        QVERIFY(lacquer.agv(id, AgvModel::LoadTextRole).toString().contains("58 perfiles"));
        QTRY_COMPARE(lacquer.fleet.production()->basketsLoaded(), 1);
        s.plant.advance(120);
        lacquer.fleet.lacquer()->press();
        QTRY_COMPARE(s.plant.callStatus(Station::Lacquer).agvId, id);
    }

    void rejectionsReachOnlyWhoAsked()
    {
        Server s;
        Screen crane, lacquer;
        QTRY_COMPARE(crane.fleet.agvs()->rowCount(), 3);
        QTRY_COMPARE(lacquer.fleet.agvs()->rowCount(), 3);
        QSignalSpy craneMessages(&crane.fleet, &Fleet::message);
        QSignalSpy lacquerMessages(&lacquer.fleet, &Fleet::message);
        crane.fleet.oven()->press();
        crane.fleet.oven()->press(); // Ya esta en camino
        QTRY_COMPARE(craneMessages.count(), 1);
        QVERIFY(craneMessages.first().first().toString().contains("en camino"));
        crane.fleet.oven()->finishLoad(6, 10);
        QTRY_COMPARE(craneMessages.count(), 2);
        crane.fleet.resume(99);
        QTRY_COMPARE(craneMessages.count(), 3);
        QCOMPARE(lacquerMessages.count(), 0);
    }

    void craneConfirmsTheSlotOverTheNetwork()
    {
        Server s;
        Screen crane;
        QTRY_COMPARE(crane.fleet.agvs()->rowCount(), 3);
        const BasketStatus b = *s.plant.stock().firstAt(Agv::BasketPlace::Oven);
        crane.fleet.oven()->press();
        QTRY_COMPARE(s.plant.callStatus(Station::Oven).phase, CallPhase::OnWay);
        const int id = s.plant.callStatus(Station::Oven).agvId;
        s.plant.advance(90);
        crane.fleet.oven()->finishLoad(b.id, b.profiles);
        QTRY_COMPARE(s.plant.status(id).destination, Agv::Zone::OvenUnload);
        s.plant.advance(90);
        QTRY_VERIFY(crane.fleet.oven()->awaitingStore());
        const QString slot = s.plant.stock().firstFreeSlot();
        crane.fleet.oven()->confirmStore(slot);
        QTRY_VERIFY(!crane.fleet.oven()->awaitingStore());
        QCOMPARE(s.plant.stock().find(b.id)->place, Agv::BasketPlace::Storage);
        QCOMPARE(s.plant.stock().find(b.id)->slot, slot);
    }

    void occupiedZoneRaisesTheAlarm()
    {
        Server s;
        Screen crane;
        QTRY_COMPARE(crane.fleet.agvs()->rowCount(), 3);
        const auto load = [&] {
            const BasketStatus b = *s.plant.stock().firstAt(Agv::BasketPlace::Oven);
            crane.fleet.oven()->finishLoad(b.id, b.profiles);
        };
        crane.fleet.oven()->press();
        QTRY_COMPARE(s.plant.callStatus(Station::Oven).phase, CallPhase::OnWay);
        const int first = s.plant.callStatus(Station::Oven).agvId;
        s.plant.advance(90);
        load();
        QTRY_COMPARE(s.plant.status(first).destination, Agv::Zone::OvenUnload);
        s.plant.setObstacle(first, true);
        crane.fleet.oven()->press();
        QTRY_COMPARE(s.plant.callStatus(Station::Oven).phase, CallPhase::OnWay);
        s.plant.advance(90);
        load();
        QTRY_VERIFY(!crane.fleet.alarms()->get(QString("zona-%1").arg(int(Agv::Zone::OvenUnload))).title.isEmpty());
    }

    void incidentsReachTheScreens()
    {
        Server s;
        Screen screen;
        QTRY_COMPARE(screen.fleet.agvs()->rowCount(), 3);
        s.plant.setFault(2, true);
        QTRY_COMPARE(screen.fleet.alarms()->count(), 1);
        QCOMPARE(screen.fleet.alarms()->get("averia-2").cause, QString("Fallo de un motor"));

        QElapsedTimer t;
        t.start();
        s.plant.setCommunicationLost(3, true);
        QTRY_COMPARE_WITH_TIMEOUT(screen.fleet.alarms()->count(), 2, 5000);
        qInfo("Alarma de AGV sin comunicacion en %lld ms", t.elapsed());
        QVERIFY(t.elapsed() < 1500); // RNF-05: menos de 2 s, con margen
        QVERIFY(!screen.fleet.alarms()->get("conexion-3").title.isEmpty());

        // Una pantalla que se conecta despues tambien tiene que enterarse
        Screen late;
        QTRY_COMPARE(late.fleet.agvs()->rowCount(), 3);
        QTRY_VERIFY(!late.fleet.alarms()->get("conexion-3").title.isEmpty());
        s.plant.setCommunicationLost(3, false);
        QTRY_VERIFY(late.agv(3, AgvModel::OnlineRole).toBool());
    }

    void alarmsAreAttendedOnce()
    {
        Server s;
        Screen crane, lacquer;
        QTRY_COMPARE(crane.fleet.agvs()->rowCount(), 3);
        QTRY_COMPARE(lacquer.fleet.agvs()->rowCount(), 3);
        const auto state = [](Screen &screen, const char *key) {
            const Alarm a = screen.fleet.alarms()->get(key);
            return a.key.isEmpty() ? QString("no esta")
                                   : QString(a.active ? "activa" : "resuelta") + (a.acknowledged ? " reconocida" : "");
        };

        // Reconocida sin resolver: sigue en los dos, pero reconocida
        s.plant.setFault(2, true);
        QTRY_COMPARE(state(crane, "averia-2"), QString("activa"));
        QTRY_COMPARE(state(lacquer, "averia-2"), QString("activa"));
        QCOMPARE(crane.fleet.alarms()->get("averia-2").time, lacquer.fleet.alarms()->get("averia-2").time);
        crane.fleet.acknowledge("averia-2");
        QTRY_COMPARE(state(crane, "averia-2"), QString("activa reconocida"));
        QTRY_COMPARE(state(lacquer, "averia-2"), QString("activa reconocida"));
        Screen late; // Uno que se conecta despues la ve igual
        QTRY_COMPARE(state(late, "averia-2"), QString("activa reconocida"));
        s.plant.setFault(2, false);
        QTRY_COMPARE(state(crane, "averia-2"), QString("no esta"));
        QTRY_COMPARE(state(lacquer, "averia-2"), QString("no esta"));

        // Obstaculo: la grua confirma la ruta libre y desaparece tambien en lacado
        crane.fleet.storage()->press();
        QTRY_COMPARE(s.plant.callStatus(Station::Storage).phase, CallPhase::OnWay);
        const int id = s.plant.callStatus(Station::Storage).agvId;
        const QByteArray key = "obstaculo-" + QByteArray::number(id);
        s.plant.setObstacle(id, true);
        s.plant.advance(1);
        QTRY_COMPARE(state(crane, key), QString("activa"));
        QTRY_COMPARE(state(lacquer, key), QString("activa"));
        s.plant.setObstacle(id, false);
        QTRY_VERIFY(crane.fleet.routeIsClear(id));
        QSignalSpy messages(&crane.fleet, &Fleet::message);
        crane.fleet.resume(id); // Lo que hace el boton RUTA LIBRE
        crane.fleet.acknowledge(key);
        QTRY_COMPARE(state(crane, key), QString("no esta"));
        QTRY_COMPARE(state(lacquer, key), QString("no esta"));
        lacquer.fleet.acknowledge(key); // Llega tarde: no pasa nada
        QTest::qWait(700);
        QCOMPARE(messages.count(), 0);

        // Resuelta sola: queda en todos hasta que alguien la reconoce, en cualquiera
        s.plant.setFault(1, true);
        QTRY_COMPARE(state(late, "averia-1"), QString("activa"));
        s.plant.setFault(1, false);
        QTRY_COMPARE(state(late, "averia-1"), QString("resuelta"));
        lacquer.fleet.acknowledge("averia-1");
        QTRY_COMPARE(state(late, "averia-1"), QString("no esta"));
        QTRY_COMPARE(state(crane, "averia-1"), QString("no esta"));
    }

    void serverFailureIsOneAlarmInTime()
    {
        QScopedPointer<Server> s(new Server);
        Screen screen;
        QTRY_COMPARE(screen.fleet.agvs()->rowCount(), 3);
        QCOMPARE(screen.fleet.alarms()->count(), 0);

        QElapsedTimer t;
        t.start();
        s.reset();
        QTRY_VERIFY_WITH_TIMEOUT(screen.fleet.alarms()->count() > 0, 5000);
        qInfo("Alarma de servidor caido en %lld ms", t.elapsed());
        QVERIFY(t.elapsed() < 2000); // RNF-05
        QTest::qWait(2500);
        QCOMPARE(screen.fleet.alarms()->count(), 1); // Una sola, no una por AGV
        QVERIFY(!screen.fleet.alarms()->get("servidor").title.isEmpty());
        for (int id = 1; id <= 3; ++id)
            QCOMPARE(screen.agv(id, AgvModel::OnlineRole).toBool(), false);
        QCOMPARE(screen.fleet.storage()->detail(), QString("Sin conexión con el servidor"));
        QSignalSpy messages(&screen.fleet, &Fleet::message);
        screen.fleet.storage()->press();
        QCOMPARE(messages.count(), 1);

        // Vuelve el servidor, reiniciado: se conecta solo y recoge los datos nuevos
        s.reset(new Server);
        s->plant.setAutomatic({Station::Oven, Station::Storage, Station::Lacquer});
        s->plant.advance(1200);
        QTRY_VERIFY_WITH_TIMEOUT(screen.agv(1, AgvModel::OnlineRole).toBool(), 15000);
        QTRY_COMPARE(screen.fleet.production()->basketsLoaded(), s->plant.hours().last().basketsLoaded
                                                                     + (s->plant.hours().size() > 1 ? s->plant.hours().first().basketsLoaded : 0));
        screen.fleet.acknowledge("servidor");
        QVERIFY(screen.fleet.alarms()->get("servidor").title.isEmpty());
    }

    void lostAgvIsReportedAfterReconnecting()
    {
        QScopedPointer<Server> s(new Server);
        Screen screen;
        QTRY_COMPARE(screen.fleet.agvs()->rowCount(), 3);
        s.reset();
        QTRY_VERIFY(!screen.fleet.alarms()->get("servidor").title.isEmpty());
        s.reset(new Server);
        s->plant.setCommunicationLost(2, true);
        QTRY_VERIFY_WITH_TIMEOUT(!screen.fleet.alarms()->get("conexion-2").title.isEmpty(), 15000);
        QVERIFY(screen.agv(1, AgvModel::OnlineRole).toBool());
    }

    void startsWithoutServer()
    {
        Screen screen;
        QTRY_COMPARE(screen.fleet.alarms()->count(), 1);
        QVERIFY(!screen.fleet.alarms()->get("servidor").title.isEmpty());
        Server s;
        QTRY_COMPARE_WITH_TIMEOUT(screen.fleet.agvs()->rowCount(), 3, 15000);
    }

    void frozenServerIsDetected()
    {
        Server s;
        Screen screen;
        QTRY_COMPARE(screen.fleet.agvs()->rowCount(), 3);
        QTest::qWait(2000);
        QCOMPARE(screen.fleet.alarms()->count(), 0); // Arrancar con normalidad no es una alarma

        // El servidor sigue conectado pero deja de contestar, como si se cortara el cable
        s.server.stop();
        QElapsedTimer t;
        t.start();
        QTRY_VERIFY_WITH_TIMEOUT(screen.fleet.alarms()->count() > 0, 5000);
        qInfo("Alarma de servidor colgado en %lld ms", t.elapsed());
        QVERIFY(t.elapsed() < 2000);
        s.server.start();
        QTRY_VERIFY_WITH_TIMEOUT(screen.agv(1, AgvModel::OnlineRole).toBool(), 15000);
    }

    void badOrdersAreRejected()
    {
        Server s;
        QTcpSocket client;
        client.connectToHost(Host, Port);
        QVERIFY(client.waitForConnected(2000));
        QTRY_COMPARE(s.server.clients(), 1);
        client.write("esto no es JSON\n");
        client.write(Protocol::encode({{"tipo", "recargar"}, {"agv", 99}}));
        client.write(Protocol::encode({{"tipo", "llamar"}, {"puesto", 7}}));
        QStringList replies;
        QTRY_VERIFY([&] {
            while (client.canReadLine()) {
                const QJsonObject message = Protocol::decode(client.readLine());
                if (message["tipo"].toString() == "rechazo")
                    replies.append(message["motivo"].toString());
            }
            return replies.size() == 3;
        }());
        QCOMPARE(replies, QStringList(3, "Orden no válida"));
        QVERIFY(s.plant.status(1).chargeRequested == false);

        // Una linea sin fin no llena la memoria del servidor: se corta la conexion
        client.write(QByteArray(Protocol::MaxLine + 10, 'x'));
        QTRY_COMPARE(s.server.clients(), 0);
    }

    void portInUseIsReported()
    {
        Server first;
        QVERIFY(first.started);
        SimulatedPlant plant;
        PlantServer second(&plant, Port, false);
        QVERIFY(!second.start());
    }
};

QTEST_GUILESS_MAIN(TestServidor)
#include "tst_servidor.moc"
