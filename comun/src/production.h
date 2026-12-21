#pragma once

#include "agvtypes.h"
#include "recordmodel.h"

#include <QObject>
#include <QVariantList>

// Pedidos, cestas y traslados de la jornada, preparados para las pantallas.
// En QML, "Fleet.production"
class Production : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Se obtiene de Fleet")

    Q_PROPERTY(RecordModel *orders READ orders CONSTANT) // Sin terminar primero
    Q_PROPERTY(RecordModel *baskets READ baskets CONSTANT) // Todas, por ubicacion
    Q_PROPERTY(RecordModel *storedBaskets READ storedBaskets CONSTANT) // Por pedido
    Q_PROPERTY(RecordModel *ovenBaskets READ ovenBaskets CONSTANT)
    Q_PROPERTY(RecordModel *storageSlots READ storageSlots CONSTANT)
    Q_PROPERTY(RecordModel *transfers READ transfers CONSTANT)

    // El pedido del que quedan cestas por enviar a lacado.
    Q_PROPERTY(QVariantMap currentOrder READ currentOrder NOTIFY changed)
    Q_PROPERTY(int basketCapacity READ basketCapacity NOTIFY changed)

    // Totales de hoy
    Q_PROPERTY(int ordersDone READ ordersDone NOTIFY changed)
    Q_PROPERTY(int ordersLeft READ ordersLeft NOTIFY changed)
    Q_PROPERTY(int basketsLoaded READ basketsLoaded NOTIFY changed)
    Q_PROPERTY(int basketsStored READ basketsStored NOTIFY changed)
    Q_PROPERTY(int basketsUnloaded READ basketsUnloaded NOTIFY changed)
    Q_PROPERTY(int profilesUnloaded READ profilesUnloaded NOTIFY changed)
    Q_PROPERTY(QString averageWait READ averageWait NOTIFY changed)
    // Por hora, para las graficas: label, ordersDone, basketsLoaded, profilesUnloaded y wait
    Q_PROPERTY(QVariantList hours READ hours NOTIFY changed)

public:
    explicit Production(QObject *parent = nullptr);

    void updateStock(const StockStatus &stock);
    void updateOrders(const QList<OrderStatus> &orders);
    void updateTransfers(const QList<TransferStatus> &transfers);
    void updateHours(const QList<HourStatus> &hours);

    RecordModel *orders() { return &m_orderModel; }
    RecordModel *baskets() { return &m_basketModel; }
    RecordModel *storedBaskets() { return &m_storedModel; }
    RecordModel *ovenBaskets() { return &m_ovenModel; }
    RecordModel *storageSlots() { return &m_slotModel; }
    RecordModel *transfers() { return &m_transferModel; }

    QVariantMap currentOrder() const { return m_currentOrder; }
    int basketCapacity() const { return m_stock.basketCapacity; }
    int ordersDone() const { return m_total.ordersDone; }
    int ordersLeft() const { return m_ordersLeft; }
    int basketsLoaded() const { return m_total.basketsLoaded; }
    int basketsStored() const { return m_storedModel.count(); }
    int basketsUnloaded() const { return m_total.basketsUnloaded; }
    int profilesUnloaded() const { return m_total.profilesUnloaded; }
    QString averageWait() const;
    QVariantList hours() const { return m_hours; }

signals:
    void changed();

private:
    QString basketPlace(const BasketStatus &basket) const;
    QVariantMap basketRow(const BasketStatus &basket) const;
    QVariantMap orderRow(const OrderStatus &order) const;
    QString lineStatus(const OrderStatus &order, const OrderLine &line) const;
    void refreshOrders(); // Depende tambien de donde estan las cestas

    StockStatus m_stock;
    QList<OrderStatus> m_orders;
    HourStatus m_total;
    int m_ordersLeft = 0;
    QVariantMap m_currentOrder;
    QVariantList m_hours;
    RecordModel m_orderModel;
    RecordModel m_basketModel;
    RecordModel m_storedModel;
    RecordModel m_ovenModel;
    RecordModel m_slotModel;
    RecordModel m_transferModel;
};
