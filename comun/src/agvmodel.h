#pragma once

#include "agvtypes.h"

#include <QAbstractListModel>
#include <QElapsedTimer>
#include <QList>

// Lista de AGV para las pantallas
class AgvModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Se obtiene de Fleet.agvs")

public:
    enum Role {
        AgvIdRole = Qt::UserRole + 1,
        StateRole,
        StateTextRole,
        BatteryRole,     // Numero, 0-100
        BatteryTextRole,
        LowBatteryRole,
        OnlineRole,
        LocationRole,    // "Almacén" o "Almacén → Cola de lacado"
        EtaRole,         // Tiempo restante de la accion en curso, "" si no hay
        LoadTextRole,
        ChargeRequestedRole
    };

    explicit AgvModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void update(const AgvStatus &status);
    const AgvStatus *find(int agvId) const; // nullptr si no existe
    bool isOnline(int agvId) const;

    // Marca como desconectados los AGV de los que no se sabe nada desde hace timeoutMs
    void setOffline(int agvId);
    void checkConnections(qint64 timeoutMs);

    static QString formatTime(double seconds); // "1:05"

signals:
    void agvChanged(int agvId);

private:
    struct Entry
    {
        AgvStatus status;
        QElapsedTimer lastSeen;
        bool online = true;
    };
    int indexOf(int agvId) const;

    QList<Entry> m_entries;
};
