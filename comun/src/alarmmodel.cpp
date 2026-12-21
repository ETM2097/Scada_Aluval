#include "alarmmodel.h"

#include <algorithm>

AlarmModel::AlarmModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int AlarmModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QHash<int, QByteArray> AlarmModel::roleNames() const
{
    return {{KeyRole, "key"}, {TitleRole, "title"}, {ActionRole, "action"},
            {PriorityRole, "priority"}, {TimeRole, "time"},   {ActiveRole, "active"},
            {AcknowledgedRole, "acknowledged"}};
}

QVariant AlarmModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid))
        return {};
    const Alarm &alarm = m_alarms.at(index.row());
    switch (role) {
    case KeyRole: return alarm.key;
    case TitleRole: return alarm.title;
    case ActionRole: return alarm.action;
    case PriorityRole: return int(alarm.priority);
    case TimeRole: return alarm.time;
    case ActiveRole: return alarm.active;
    case AcknowledgedRole: return alarm.acknowledged;
    }
    return {};
}

int AlarmModel::indexOf(const QString &key) const
{
    for (int i = 0; i < m_alarms.size(); ++i) {
        if (m_alarms.at(i).key == key)
            return i;
    }
    return -1;
}

void AlarmModel::setAlarms(QList<Alarm> alarms)
{
    // Ordenamos respecto a la prioridad que tengan
    std::stable_sort(alarms.begin(), alarms.end(), [](const Alarm &a, const Alarm &b) {
        return a.priority != b.priority ? a.priority < b.priority : a.time < b.time;
    });
    const auto same = [](const Alarm &a, const Alarm &b) { return a.key == b.key && a.time == b.time; };

    bool rowsChanged = false;
    for (int row = int(m_alarms.size()) - 1; row >= 0; --row) {
        // Comprueba si la alrma está en la lista, si no, la quita
        if (std::none_of(alarms.cbegin(), alarms.cend(), [&](const Alarm &a) { return same(a, m_alarms.at(row)); })) {
            // Aviso de la intención borrado
            beginRemoveRows({}, row, row);
            // Quitamos de la lista
            m_alarms.removeAt(row);
            // Avisamos que ya ha sido borrado
            endRemoveRows();
            rowsChanged = true;
        }
    }
    // Añadimos las alarmas nuevas
    for (int row = 0; row < alarms.size(); ++row) {
        if (row >= m_alarms.size() || !same(m_alarms.at(row), alarms.at(row))) {
            beginInsertRows({}, row, row);
            m_alarms.insert(row, alarms.at(row));
            endInsertRows();
            rowsChanged = true;
        } else if (m_alarms.at(row) != alarms.at(row)) {
            m_alarms[row] = alarms.at(row);
            emit dataChanged(index(row), index(row));
        }
    }
    if (rowsChanged)
        emit countChanged();
}

Alarm AlarmModel::get(const QString &key) const
{
    const int row = indexOf(key);
    return row < 0 ? Alarm{} : m_alarms.at(row);
}
