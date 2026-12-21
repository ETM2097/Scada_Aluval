#pragma once

#include <QDateTime>
#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

struct Alarm
{
    Q_GADGET
    QML_VALUE_TYPE(alarm)
    Q_PROPERTY(QString key MEMBER key)
    Q_PROPERTY(int agvId MEMBER agvId)
    Q_PROPERTY(int priority MEMBER priority)
    Q_PROPERTY(QString title MEMBER title)
    Q_PROPERTY(QString cause MEMBER cause)
    Q_PROPERTY(QString location MEMBER location)
    Q_PROPERTY(QString action MEMBER action)
    Q_PROPERTY(QDateTime time MEMBER time)
    Q_PROPERTY(bool isObstacle MEMBER isObstacle)
    Q_PROPERTY(bool technicianOnly MEMBER technicianOnly)

public:
    enum Priority { Critical, High, Warning }; // De mas a menos grave

    QString key; // Identifica la incidencia: la misma no se repite en la lista
    int agvId = 0;
    int priority = Warning;
    QString title;
    QString cause;
    QString location;
    QString action;
    QDateTime time;
    bool isObstacle = false;
    bool technicianOnly = false; // El operador la ve, pero no puede reconocerla
    bool active = true;        // La incidencia sigue sin resolver
    bool acknowledged = false; // Un operario la ha reconocido, en cualquier terminal

    bool operator==(const Alarm &o) const
    {
        return key == o.key && agvId == o.agvId && priority == o.priority && title == o.title && cause == o.cause
               && location == o.location && action == o.action && time == o.time && isObstacle == o.isObstacle
               && technicianOnly == o.technicianOnly && active == o.active && acknowledged == o.acknowledged;
    }
    bool operator!=(const Alarm &o) const { return !(*this == o); }
};
