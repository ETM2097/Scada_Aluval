#pragma once

#include "agvtypes.h"
#include "alarm.h"

#include <QList>

// Alarmas vigentes. Una alarma desaparece cuando esta resuelta Y reconocida: si se resuelve
// sola, el operario aun se entera.
//
// Las de los AGV las lleva la planta. Las funciones devuelven si ha cambiado algo.
class AlarmRegister
{
public:
    bool raise(const Alarm &alarm); // Sin efecto si ya estaba activa
    bool clear(const QString &key); // La incidencia se ha resuelto
    bool acknowledge(const QString &key);

    // Alarmas de un AGV segun su estado (apartado 11 de la memoria)
    bool updateAgv(const AgvStatus &status, bool online, const QDateTime &now);

    bool contains(const QString &key) const { return indexOf(key) >= 0; }
    const QList<Alarm> &alarms() const { return m_alarms; }

private:
    int indexOf(const QString &key) const;

    QList<Alarm> m_alarms;
};
