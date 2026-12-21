#pragma once

#include <QAbstractListModel>
#include <QList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// Lista de solo lectura para QML. Cada fila es un mapa cuyas claves son los roles.
class RecordModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Se obtiene de Fleet.production")
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    // El primer rol identifica la fila
    explicit RecordModel(const QList<QByteArray> &roles, QObject *parent = nullptr);

    int count() const { return int(m_rows.size()); }
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Cambia solo lo que es distinto, para que las listas no pierdan el desplazamiento
    void setRows(const QList<QVariantMap> &rows);
    const QList<QVariantMap> &rows() const { return m_rows; }

signals:
    void countChanged();

private:
    QVariant keyOf(const QVariantMap &row) const { return row.value(m_key); }

    QList<QByteArray> m_roles;
    QString m_key;
    QList<QVariantMap> m_rows;
};
