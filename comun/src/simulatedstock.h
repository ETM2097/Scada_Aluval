#pragma once

#include "agvtypes.h"

#include <QDate>
#include <QList>
#include <QStringList>

// Pedidos y cestas de la planta simulada: que se ha pedido, donde esta cada cesta y que
// saca el horno. En una planta real, estos datos vendrian del sistema de la planta.
class SimulatedStock
{
public:
    explicit SimulatedStock(QDate today);

    static constexpr int BasketCapacity = 60; // Perfiles que caben en una cesta

    const QList<OrderStatus> &orders() const { return m_orders; }
    StockStatus status() const;

    const BasketStatus *find(int basketId) const;
    // La siguiente que toca: la del pedido mas antiguo. nullptr si no hay
    const BasketStatus *firstAt(Agv::BasketPlace place) const;

    bool isFreeSlot(const QString &slot) const;
    QString firstFreeSlot() const; // Vacio si el almacen esta lleno

    int freeSlots() const;
    // Cestas que lleva un AGV al almacen y todavia no tienen ubicacion
    int onTheWayToStorage() const;

    // Se carga en un AGV con los bultos contados. toLacquer: va a lacado, no al almacen
    void load(int basketId, int agvId, int profiles, bool toLacquer);
    void store(int basketId, const QString &slot); // Queda en la ubicacion que confirma el operario
    bool deliver(int basketId); // Descargada en lacado. true si termina su pedido
    void remove(int basketId);

    void startDay(QDate today); // Quita los pedidos terminados

private:
    OrderStatus *order(int orderId);
    OrderLine *lineOf(const BasketStatus &basket);
    BasketStatus *basket(int basketId);
    void addOrder(QDate date);
    void addBasket(const OrderStatus &order, const OrderLine &line, int profiles,
                   Agv::BasketPlace place, const QString &slot);
    int planned(const OrderStatus &order, const OrderLine &line) const;
    void replenish(); // Nuevos pedidos y siguiente cesta del horno

    QDate m_today;
    QStringList m_slotNames;
    QList<OrderStatus> m_orders;
    QList<BasketStatus> m_baskets;
    int m_lastOrder = 0;
    int m_lastBasket = 0;
};
