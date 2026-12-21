#include "agvmodel.h"

#include <QtMath>

using Agv::LoadKind;
using Agv::State;
using Agv::Zone;

AgvModel::AgvModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int AgvModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_entries.size());
}

QHash<int, QByteArray> AgvModel::roleNames() const
{
    return {{AgvIdRole, "agvId"},
            {StateRole, "agvState"},
            {StateTextRole, "stateText"},
            {BatteryRole, "battery"},
            {BatteryTextRole, "batteryText"},
            {LowBatteryRole, "lowBattery"},
            {OnlineRole, "online"},
            {LocationRole, "location"},
            {EtaRole, "eta"},
            {LoadTextRole, "loadText"},
            {ChargeRequestedRole, "chargeRequested"}};
}

QString AgvModel::formatTime(double seconds)
{
    if (seconds < 0.0)
        return {};
    const int total = qCeil(seconds);
    return QStringLiteral("%1:%2").arg(total / 60).arg(total % 60, 2, 10, QLatin1Char('0'));
}

QVariant AgvModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid))
        return {};

    const Entry &entry = m_entries.at(index.row());
    const AgvStatus &s = entry.status;
    const State state = entry.online ? s.state : State::Offline;

    switch (role) {
    case AgvIdRole:       return s.id;
    case StateRole:       return QVariant::fromValue(state);
    case StateTextRole:   return Agv::stateText(state, s.load.kind);
    case BatteryRole:     return s.battery;
    case BatteryTextRole: return entry.online ? QStringLiteral("%1%").arg(qFloor(s.battery))
                                              : QStringLiteral("--");
    case LowBatteryRole:  return entry.online && s.battery < Agv::LowBattery;
    case OnlineRole:      return entry.online;
    case LocationRole:
        if (s.destination == Zone::None)
            return Agv::zoneText(s.zone);
        return QStringLiteral("%1 → %2").arg(Agv::zoneText(s.zone), Agv::zoneText(s.destination));
    case EtaRole:         return entry.online ? formatTime(s.etaSeconds) : QString();
    case LoadTextRole:
        switch (s.load.kind) {
        case LoadKind::None:        return QStringLiteral("Vacío");
        case LoadKind::EmptyBasket: return QStringLiteral("Cesta #%1 vacía").arg(s.load.basketId);
        case LoadKind::FullBasket:
            return QStringLiteral("Cesta #%1 · %2 perfiles\n%3")
                .arg(s.load.basketId).arg(s.load.profiles).arg(s.load.product.text());
        }
        return {};
    case ChargeRequestedRole: return s.chargeRequested;
    }
    return {};
}

int AgvModel::indexOf(int agvId) const
{
    for (int i = 0; i < m_entries.size(); ++i) {
        if (m_entries.at(i).status.id == agvId)
            return i;
    }
    return -1;
}

const AgvStatus *AgvModel::find(int agvId) const
{
    const int row = indexOf(agvId);
    return row < 0 ? nullptr : &m_entries.at(row).status;
}

bool AgvModel::isOnline(int agvId) const
{
    const int row = indexOf(agvId);
    return row >= 0 && m_entries.at(row).online;
}

void AgvModel::update(const AgvStatus &status)
{
    int row = indexOf(status.id);
    if (row < 0) {
        row = 0;
        while (row < m_entries.size() && m_entries.at(row).status.id < status.id)
            ++row;
        beginInsertRows({}, row, row);
        m_entries.insert(row, Entry{});
        m_entries[row].status = status;
        m_entries[row].lastSeen.start();
        endInsertRows();
    } else {
        Entry &entry = m_entries[row];
        entry.status = status;
        entry.online = true;
        entry.lastSeen.restart();
        emit dataChanged(index(row), index(row));
    }
    emit agvChanged(status.id);
}

void AgvModel::setOffline(int agvId)
{
    const int row = indexOf(agvId);
    if (row < 0 || !m_entries.at(row).online)
        return;
    m_entries[row].online = false;
    emit dataChanged(index(row), index(row));
    emit agvChanged(agvId);
}

void AgvModel::checkConnections(qint64 timeoutMs)
{
    for (int row = 0; row < m_entries.size(); ++row) {
        if (m_entries.at(row).lastSeen.hasExpired(timeoutMs))
            setOffline(m_entries.at(row).status.id);
    }
}
