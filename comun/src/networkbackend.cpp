#include "networkbackend.h"

#include "networkprotocol.h"

#include <QJsonArray>

using Agv::Station;

namespace {
constexpr int CheckPeriod = 200; // ms
// Menos que el limite con el que Fleet da un AGV por perdido: si falla el servidor, la
// alarma es del servidor y no una por cada AGV
constexpr qint64 DataTimeout = 1200;     // ms
constexpr qint64 ReconnectPeriod = 2000; // ms
constexpr qint64 HungTimeout = 5000;     // ms sin datos para cortar y volver a conectar
constexpr Station AllStations[] = {Station::Oven, Station::Storage, Station::Lacquer};
}

NetworkBackend::NetworkBackend(const QString &host, quint16 port, QObject *parent)
    : AgvBackend(parent)
    , m_host(host)
    , m_port(port)
{
    m_checkTimer.setInterval(CheckPeriod);
    connect(&m_checkTimer, &QTimer::timeout, this, &NetworkBackend::checkConnection);
    connect(&m_socket, &QTcpSocket::readyRead, this, &NetworkBackend::read);
    connect(&m_socket, &QTcpSocket::disconnected, this, [this] { setConnected(false); });
}

// El socket avisa de la desconexion al destruirse, cuando el resto de esta clase ya no existe
NetworkBackend::~NetworkBackend()
{
    m_socket.disconnect(this);
}

// --- Conexion ---

void NetworkBackend::start()
{
    m_lastData.start();
    connectToServer();
    m_checkTimer.start();
}

void NetworkBackend::connectToServer()
{
    m_lastAttempt.start();
    m_socket.abort();
    m_socket.connectToHost(m_host, m_port);
}

void NetworkBackend::checkConnection()
{
    if (m_lastData.hasExpired(DataTimeout))
        setConnected(false);

    const bool idle = m_socket.state() == QAbstractSocket::UnconnectedState;
    if (idle && m_lastAttempt.hasExpired(ReconnectPeriod))
        connectToServer();
    else if (!idle && m_lastData.hasExpired(HungTimeout) && m_lastAttempt.hasExpired(HungTimeout))
        connectToServer(); // Conectado pero sin datos: el servidor esta colgado o la red cortada
}

void NetworkBackend::setConnected(bool connected)
{
    if (connected == m_connected)
        return;
    m_connected = connected;
    m_knownAgvs.clear(); // Al volver hay que avisar otra vez de los AGV sin comunicacion
    emit connectionChanged();
}

// --- Datos ---

void NetworkBackend::read()
{
    while (m_socket.canReadLine())
        handle(Protocol::decode(m_socket.readLine()));
    if (m_socket.bytesAvailable() > Protocol::MaxLine)
        m_socket.abort(); // No es el servidor de la planta
}

void NetworkBackend::handle(const QJsonObject &message)
{
    const QString type = message["tipo"].toString();
    const QJsonValue data = message["datos"];

    if (type == u"estado") {
        m_now = Protocol::dateFrom(message["hora"]);
        m_lastData.start();
        setConnected(true);
        for (const QJsonValue &value : message["agvs"].toArray()) {
            const QJsonObject agv = value.toObject();
            const int id = agv["id"].toInt();
            const bool online = agv["conectado"].toBool();
            // De un AGV sin comunicacion se publica lo ultimo que se supo una sola vez, para
            // que salga en la lista
            if (online || !m_knownAgvs.contains(id)) {
                m_knownAgvs.insert(id);
                emit agvUpdated(Protocol::agvFromJson(agv));
            }
            if (!online)
                emit agvLost(id);
        }
        const QJsonArray calls = message["puestos"].toArray();
        for (Station station : AllStations)
            emit callUpdated(station, Protocol::callFromJson(calls.at(int(station)).toObject()));
    } else if (type == u"almacen") {
        emit stockUpdated(Protocol::stockFromJson(data));
    } else if (type == u"pedidos") {
        emit ordersUpdated(Protocol::ordersFromJson(data));
    } else if (type == u"traslados") {
        emit transfersUpdated(Protocol::transfersFromJson(data));
    } else if (type == u"horas") {
        emit hoursUpdated(Protocol::hoursFromJson(data));
    } else if (type == u"alarmas") {
        emit alarmsUpdated(Protocol::alarmsFromJson(data));
    } else if (type == u"rechazo") {
        emit commandRejected(message["motivo"].toString());
    } else if (type == u"zonaOcupada") {
        emit zoneOccupied(Agv::Zone(message["zona"].toInt()));
    }
}

// --- Ordenes ---

void NetworkBackend::send(const QJsonObject &order)
{
    if (m_connected)
        m_socket.write(Protocol::encode(order));
    else
        emit commandRejected(QStringLiteral("Sin conexión con el servidor: la orden no se ha enviado"));
}

void NetworkBackend::requestCall(Station station)
{
    send({{"tipo", "llamar"}, {"puesto", int(station)}});
}

void NetworkBackend::requestFinishLoad(Station station, int basketId, int profiles)
{
    send({{"tipo", "finalizarCarga"},
          {"puesto", int(station)},
          {"cesta", basketId},
          {"perfiles", profiles}});
}

void NetworkBackend::requestStore(int agvId, const QString &slot)
{
    send({{"tipo", "guardar"}, {"agv", agvId}, {"ubicacion", slot}});
}

void NetworkBackend::requestCharge(int agvId)
{
    send({{"tipo", "recargar"}, {"agv", agvId}});
}

void NetworkBackend::requestResume(int agvId)
{
    send({{"tipo", "reanudar"}, {"agv", agvId}});
}

void NetworkBackend::requestAcknowledge(const QString &alarmKey)
{
    send({{"tipo", "reconocer"}, {"alarma", alarmKey}});
}
