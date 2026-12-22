#include "callpoint.h"

#include "agvmodel.h"

using Agv::CallPhase;

CallPoint::CallPoint(Agv::Station station, const QString &callText, const QString &sendText,
                     QObject *parent)
    : QObject(parent)
    , m_station(station)
    , m_callText(callText)
    , m_sendText(sendText)
{
}

QString CallPoint::text() const
{
    switch (m_status.phase) {
    case CallPhase::Free: return m_callText;
    case CallPhase::Pending: return QStringLiteral("ESPERANDO AGV");
    case CallPhase::OnWay: return QStringLiteral("AGV #%1 EN CAMINO").arg(m_status.agvId);
    case CallPhase::AwaitingLoad:
        return m_station == Agv::Station::Oven ? QStringLiteral("CARGAR CESTA DEL HORNO")
                                               : QStringLiteral("CARGAR CESTA DE ALMACÉN");
    case CallPhase::Working: return QStringLiteral("DESCARGANDO AGV #%1").arg(m_status.agvId);
    case CallPhase::ReadyToSend: return m_sendText;
    case CallPhase::AwaitingStore: return QStringLiteral("GUARDAR CESTA EN EL ALMACÉN");
    }
    return {};
}

QString CallPoint::detail() const
{
    if (!m_connected)
        return QStringLiteral("Sin conexión con el servidor");
    if (m_status.stopped)
        return QStringLiteral("AGV #%1 detenido: ver alarmas").arg(m_status.agvId);
    const QString time = AgvModel::formatTime(m_status.etaSeconds);
    switch (m_status.phase) {
    case CallPhase::Free:        return {};
    case CallPhase::Pending:
        return m_station == Agv::Station::Lacquer
                   ? QStringLiteral("No hay ninguna cesta en la cola")
                   : QStringLiteral("No hay AGV libres con batería suficiente");
    case CallPhase::OnWay:
        switch (m_station) {
        case Agv::Station::Oven: return QStringLiteral("Llega al horno en %1").arg(time);
        case Agv::Station::Storage: return QStringLiteral("Llega al almacén en %1").arg(time);
        case Agv::Station::Lacquer: return QStringLiteral("Llega en %1").arg(time);
        }
        return {};
    case CallPhase::AwaitingLoad: return QStringLiteral("AGV #%1 en la zona").arg(m_status.agvId);
    case CallPhase::Working: return QStringLiteral("Termina en %1").arg(time);
    case CallPhase::ReadyToSend: return QStringLiteral("AGV #%1 listo").arg(m_status.agvId);
    case CallPhase::AwaitingStore: return QStringLiteral("AGV #%1 en el almacén").arg(m_status.agvId);
    }
    return {};
}

bool CallPoint::inProgress() const
{
    return m_connected
           && (m_status.phase == CallPhase::Pending
               || (m_status.phase == CallPhase::OnWay && !m_status.stopped));
}

bool CallPoint::ready() const
{
    return m_connected
           && (m_status.phase == CallPhase::ReadyToSend || awaitingLoad() || awaitingStore())
           && !m_status.stopped;
}

void CallPoint::setConnected(bool connected)
{
    m_connected = connected;
    emit changed();
}

void CallPoint::update(const CallStatus &status)
{
    m_status = status;
    emit changed();
}
