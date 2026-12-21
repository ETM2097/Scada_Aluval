#pragma once

#include "alarm.h"

#include <QAbstractListModel>
#include <QList>
#include <QtQml/qqmlregistration.h>

// Lista de alarmas para las pantallas: por gravedad y, despues, por hora
class AlarmModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Se obtiene de Fleet.alarms")
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int highestPriority READ highestPriority NOTIFY countChanged) // -1 sin alarmas

public:
    enum Role {
        KeyRole = Qt::UserRole + 1,
        TitleRole,
        ActionRole,
        PriorityRole,
        TimeRole,
        ActiveRole,
        AcknowledgedRole
    };

    explicit AlarmModel(QObject *parent = nullptr);

    int count() const { return int(m_alarms.size()); }
    int highestPriority() const { return m_alarms.isEmpty() ? -1 : int(m_alarms.first().priority); }
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setAlarms(QList<Alarm> alarms); // La lista completa

    Q_INVOKABLE Alarm get(const QString &key) const;

signals:
    void countChanged();

private:
    int indexOf(const QString &key) const;

    QList<Alarm> m_alarms;
};
