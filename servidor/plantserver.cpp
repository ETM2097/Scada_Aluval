#include "plantserver.h"

#include "networkprotocol.h"
#include "simulatedplant.h"

#include <QJsonArray>
#include <QSysInfo>
#include <QTcpSocket>

using Agv::Station;

namespace {
constexpr Station AllStations[] = {Station::Oven, Station::Storage, Station::Lacquer};
}

PlantServer::PlantServer(SimulatedPlant *plant, quint16 port, bool allInterfaces, QObject *parent)
    : QObject(parent)
    , m_plant(plant)
    , m_port(port)
    , m_allInterfaces(allInterfaces)
    , m_address(QStringLiteral("%1:%2").arg(allInterfaces ? QSysInfo::machineHostName()
                                                          : QStringLiteral("127.0.0.1"))
                    .arg(port))
{
    connect(&m_server, &QTcpServer::newConnection, this, &PlantServer::accept);

    // Las listas se mandan solo cuando cambian; el estado, cada vez que publica la planta
    connect(plant, &SimulatedPlant::published, this, [this] { sendToAll(state()); });
    connect(plant, &AgvBackend::stockUpdated, this,
            [this](const StockStatus &s) { setList(QStringLiteral("almacen"), Protocol::toJson(s)); });
    connect(plant, &AgvBackend::ordersUpdated, this,
            [this](const QList<OrderStatus> &o) { setList(QStringLiteral("pedidos"), Protocol::toJson(o)); });
    connect(plant, &AgvBackend::transfersUpdated, this,
            [this](const QList<TransferStatus> &t) { setList(QStringLiteral("traslados"), Protocol::toJson(t)); });
    connect(plant, &AgvBackend::hoursUpdated, this,
            [this](const QList<HourStatus> &h) { setList(QStringLiteral("horas"), Protocol::toJson(h)); });
    connect(plant, &AgvBackend::alarmsUpdated, this,
            [this](const QList<Alarm> &a) { setList(QStringLiteral("alarmas"), Protocol::toJson(a)); });
}

bool PlantServer::start()
{
    m_publishing = true;
    return m_server.isListening()
           || m_server.listen(m_allInterfaces ? QHostAddress::Any : QHostAddress::LocalHost, m_port);
}

void PlantServer::stop()
{
    m_publishing = false;
}

// --- Conexiones ---

void PlantServer::accept()
{
    while (QTcpSocket *client = m_server.nextPendingConnection()) {
        client->setParent(this);
        m_clients.append(client);
        connect(client, &QTcpSocket::readyRead, this, [this, client] { read(client); });
        connect(client, &QTcpSocket::disconnected, this, [this, client] {
            m_clients.removeOne(client);
            client->deleteLater();
            emit clientsChanged();
        });
        // Lo que ya tienen las demas pantallas
        for (const QByteArray &list : std::as_const(m_lists))
            client->write(list);
        client->write(state());
        emit clientsChanged();
    }
}

void PlantServer::read(QTcpSocket *client)
{
    while (client->canReadLine()) {
        const QJsonObject order = Protocol::decode(client->readLine());
        if (m_publishing)
            execute(client, order);
    }
    if (client->bytesAvailable() > Protocol::MaxLine)
        client->abort(); // No es una pantalla
}

void PlantServer::sendToAll(const QByteArray &message)
{
    if (!m_publishing)
        return;
    for (QTcpSocket *client : std::as_const(m_clients))
        client->write(message);
}

// --- Datos ---

void PlantServer::setList(const QString &type, const QJsonValue &data)
{
    const QByteArray message = Protocol::encode({{"tipo", type}, {"datos", data}});
    m_lists.insert(type, message);
    sendToAll(message);
}

QByteArray PlantServer::state()
{
    QJsonArray agvs;
    for (int id = 1; id <= m_plant->agvCount(); ++id) {
        // Sin comunicacion no se sabe nada nuevo del AGV
        const bool connected = !m_plant->communicationLost(id);
        if (connected || !m_lastKnown.contains(id))
            m_lastKnown.insert(id, Protocol::toJson(m_plant->status(id), true));
        QJsonObject agv = m_lastKnown.value(id);
        agv["conectado"] = connected;
        agvs.append(agv);
    }
    QJsonArray calls;
    for (Station station : AllStations)
        calls.append(Protocol::toJson(m_plant->callStatus(station)));
    return Protocol::encode({{"tipo", "estado"},
                             {"hora", Protocol::dateText(m_plant->now())},
                             {"agvs", agvs},
                             {"puestos", calls}});
}

// --- Ordenes ---

void PlantServer::execute(QTcpSocket *client, const QJsonObject &order)
{
    // La planta contesta con estas senales antes de volver de la llamada. La respuesta es
    // solo para la pantalla que ha mandado la orden
    QString reason;
    int occupied = 0;
    const auto onRejected = connect(m_plant, &AgvBackend::commandRejected, this,
                                    [&](const QString &text) { reason = text; });
    const auto onOccupied = connect(m_plant, &AgvBackend::zoneOccupied, this,
                                    [&](Agv::Zone zone) { occupied = int(zone); });

    const QString type = order["tipo"].toString();
    const int station = order["puesto"].toInt(-1);
    const int agv = order["agv"].toInt();
    const bool validStation = station >= int(Station::Oven) && station <= int(Station::Lacquer);
    const bool validAgv = agv >= 1 && agv <= m_plant->agvCount();
    if (type == u"llamar" && validStation)
        m_plant->requestCall(Station(station));
    else if (type == u"finalizarCarga" && validStation)
        m_plant->requestFinishLoad(Station(station), order["cesta"].toInt(), order["perfiles"].toInt());
    else if (type == u"guardar" && validAgv)
        m_plant->requestStore(agv, order["ubicacion"].toString());
    else if (type == u"recargar" && validAgv)
        m_plant->requestCharge(agv);
    else if (type == u"reanudar" && validAgv)
        m_plant->requestResume(agv);
    else if (type == u"reconocer")
        m_plant->requestAcknowledge(order["alarma"].toString());
    else
        reason = QStringLiteral("Orden no válida");

    disconnect(onRejected);
    disconnect(onOccupied);
    if (occupied != 0)
        client->write(Protocol::encode({{"tipo", "zonaOcupada"}, {"zona", occupied}}));
    else if (!reason.isEmpty())
        client->write(Protocol::encode({{"tipo", "rechazo"}, {"motivo", reason}}));
}
