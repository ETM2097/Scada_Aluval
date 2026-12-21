#include "alarmregister.h"

#include <QtMath>

using Agv::State;
using Agv::Zone;

// Obtener índice de la alarma
int AlarmRegister::indexOf(const QString &key) const
{
    for (int i = 0; i < m_alarms.size(); ++i) {
        if (m_alarms.at(i).key == key)
            return i;
    }
    return -1;
}

// Activar una alarma
bool AlarmRegister::raise(const Alarm &alarm)
{
    const int existing = indexOf(alarm.key);
    if (existing >= 0) {
        // Si exite y está activa, retornamos
        if (m_alarms.at(existing).active)
            return false;
        // Si existe y no está activa, es por que ya se solucionó, pero no se borró (ej. se quitó solo un obstáculo)
        m_alarms.removeAt(existing);
    }
    m_alarms.append(alarm);
    return true;
}

// Borrar alarmas
bool AlarmRegister::clear(const QString &key)
{
    const int i = indexOf(key);
    if (i < 0 || !m_alarms.at(i).active)
        return false;
    if (m_alarms.at(i).acknowledged)
        m_alarms.removeAt(i);
    else
        m_alarms[i].active = false;
    return true;
}

// Método para solucionar y quitar las alertas
bool AlarmRegister::acknowledge(const QString &key)
{
    // Comprobamos que esté activa, si está activa, cambiamos su tipo a reconocida
    // Si no está activa, la eliminamos (ej. Se reconoce una avería, pero sigue activa hasta que la resuelva el técnico)
    const int i = indexOf(key);
    if (i < 0 || m_alarms.at(i).acknowledged)
        return false;
    if (m_alarms.at(i).active)
        m_alarms[i].acknowledged = true;
    else
        m_alarms.removeAt(i);
    return true;
}

// Actualiza la alarma relacionada a un AGV
bool AlarmRegister::updateAgv(const AgvStatus &s, bool online, const QDateTime &now)
{
    const int agvId = s.id;
    bool changed = false;
    //
    const auto set = [&](bool present, Alarm alarm) {
        alarm.time = now;
        changed |= present ? raise(alarm) : clear(alarm.key);
    };

    QString location = Agv::zoneText(s.zone);
    if (s.destination != Zone::None)
        location = QStringLiteral("De %1 a %2, a %3 m del destino")
                       .arg(Agv::zoneText(s.zone), Agv::zoneText(s.destination))
                       .arg(qCeil(s.remainingMeters));

    Alarm alarm;
    alarm.agvId = agvId;
    alarm.location = location;

    alarm.key = QStringLiteral("conexion-%1").arg(agvId);
    alarm.priority = Alarm::High;
    alarm.title = QStringLiteral("AGV #%1 sin comunicación").arg(agvId);
    alarm.cause = QStringLiteral("El AGV ha dejado de responder al sistema");
    alarm.location = QStringLiteral("Última posición: %1").arg(location);
    alarm.action = QStringLiteral("Comprobar la cobertura de red y, si sigue, avisar al técnico");
    set(!online, alarm);

    // Sin comunicacion no se sabe si lo demas se ha resuelto
    if (!online)
        return changed;
    alarm.location = location;

    alarm.key = QStringLiteral("averia-%1").arg(agvId);
    alarm.priority = Alarm::Critical;
    alarm.title = QStringLiteral("Avería del AGV #%1").arg(agvId);
    alarm.cause = s.faultCause;
    alarm.action = QStringLiteral("Avisar al técnico");
    alarm.technicianOnly = true;
    set(s.state == State::Fault, alarm);
    alarm.technicianOnly = false;

    alarm.key = QStringLiteral("obstaculo-%1").arg(agvId);
    alarm.priority = Alarm::High;
    alarm.title = QStringLiteral("AGV #%1 detenido por obstáculo").arg(agvId);
    alarm.cause = QStringLiteral("Hay un obstáculo en la ruta");
    alarm.action = QStringLiteral("Retirar el obstáculo y confirmar que la ruta está libre");
    alarm.isObstacle = true;
    // Si ademas se averia, el obstaculo sigue pendiente
    if (s.state != State::Fault)
        set(s.state == State::Blocked, alarm);
    alarm.isObstacle = false;

    alarm.key = QStringLiteral("bateria-%1").arg(agvId);
    alarm.priority = Alarm::Warning;
    alarm.title = QStringLiteral("Batería baja del AGV #%1").arg(agvId);
    alarm.cause = QStringLiteral("Batería por debajo del %1%").arg(int(Agv::LowBattery));
    alarm.action = QStringLiteral("Enviar a recargar cuando termine el traslado");
    set(s.battery < Agv::LowBattery, alarm);
    return changed;
}
