#include "recordmodel.h"

#include <algorithm>

RecordModel::RecordModel(const QList<QByteArray> &roles, QObject *parent)
    : QAbstractListModel(parent)
    , m_roles(roles)
    , m_key(QString::fromLatin1(roles.first()))
{
}

int RecordModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QHash<int, QByteArray> RecordModel::roleNames() const
{
    QHash<int, QByteArray> names;
    for (int i = 0; i < m_roles.size(); ++i)
        names.insert(Qt::UserRole + 1 + i, m_roles.at(i));
    return names;
}

QVariant RecordModel::data(const QModelIndex &index, int role) const
{
    const int i = role - Qt::UserRole - 1;
    if (!checkIndex(index, CheckIndexOption::IndexIsValid) || i < 0 || i >= m_roles.size())
        return {};
    return m_rows.at(index.row()).value(QString::fromLatin1(m_roles.at(i)));
}

void RecordModel::setRows(const QList<QVariantMap> &rows)
{
    const int oldCount = count();
    const auto find = [this](const QList<QVariantMap> &list, qsizetype from, const QVariant &key) {
        const auto it = std::find_if(list.begin() + from, list.end(),
                                     [&](const QVariantMap &row) { return keyOf(row) == key; });
        return it == list.end() ? -1 : int(it - list.begin());
    };

    for (int i = count() - 1; i >= 0; --i) {
        if (find(rows, 0, keyOf(m_rows.at(i))) < 0) {
            beginRemoveRows({}, i, i);
            m_rows.removeAt(i);
            endRemoveRows();
        }
    }
    for (int i = 0; i < rows.size(); ++i) {
        const int current = find(m_rows, i, keyOf(rows.at(i)));
        if (current < 0) {
            beginInsertRows({}, i, i);
            m_rows.insert(i, rows.at(i));
            endInsertRows();
            continue;
        }
        if (current != i) {
            beginMoveRows({}, current, current, {}, i);
            m_rows.move(current, i);
            endMoveRows();
        }
        if (m_rows.at(i) != rows.at(i)) {
            m_rows[i] = rows.at(i);
            emit dataChanged(index(i), index(i));
        }
    }
    if (count() != oldCount)
        emit countChanged();
}
