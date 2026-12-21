#include "production.h"

#include "agvmodel.h"

#include <algorithm>

using Agv::BasketPlace;
using Agv::OrderState;

namespace {
constexpr int ChartHours = 8; // Horas que caben en una grafica

const QList<QByteArray> BasketRoles{"basketId", "title", "place", "content", "orderText", "profiles"};

QString orderNumber(int id)
{
    return QStringLiteral("#%1").arg(id, 4, 10, QLatin1Char('0'));
}

QString stateText(OrderState state)
{
    switch (state) {
    case OrderState::Waiting:    return QStringLiteral("Pendiente");
    case OrderState::InProgress: return QStringLiteral("En curso");
    case OrderState::Done:       return QStringLiteral("Terminado");
    }
    return {};
}
}

Production::Production(QObject *parent)
    : QObject(parent)
    , m_orderModel({"orderId", "number", "company", "date", "done", "stateText", "lines"})
    , m_basketModel(BasketRoles)
    , m_storedModel(BasketRoles)
    , m_ovenModel(BasketRoles)
    , m_slotModel({"slotName", "available"})
    , m_transferModel({"transferId", "title", "route", "times", "finished"})
{
}

// --- Cestas ---

QString Production::basketPlace(const BasketStatus &basket) const
{
    switch (basket.place) {
    case BasketPlace::Oven:    return QStringLiteral("Horno");
    case BasketPlace::Storage: return basket.slot;
    case BasketPlace::OnAgv:   return QStringLiteral("AGV #%1").arg(basket.agvId);
    }
    return {};
}

QVariantMap Production::basketRow(const BasketStatus &basket) const
{
    return {{"basketId", basket.id},
            {"title", QStringLiteral("Cesta #%1").arg(basket.id)},
            {"place", basketPlace(basket)},
            {"content", basket.profiles == 0 ? QStringLiteral("Vacía")
                                             : QStringLiteral("%1 perfiles · %2")
                                                   .arg(basket.profiles)
                                                   .arg(basket.product.text())},
            {"orderText", QStringLiteral("Pedido %1").arg(orderNumber(basket.orderId))},
            {"profiles", basket.profiles}};
}

void Production::updateStock(const StockStatus &stock)
{
    m_stock = stock;

    QList<BasketStatus> baskets = stock.baskets;
    const auto rowsAt = [&](BasketPlace place) {
        QList<QVariantMap> rows;
        for (const BasketStatus &b : std::as_const(baskets)) {
            if (b.place == place)
                rows.append(basketRow(b));
        }
        return rows;
    };

    // Primero el almacen, por ubicacion; despues las del horno y las que lleva un AGV
    std::sort(baskets.begin(), baskets.end(), [](const BasketStatus &a, const BasketStatus &b) {
        return a.slot < b.slot;
    });
    m_basketModel.setRows(rowsAt(BasketPlace::Storage) + rowsAt(BasketPlace::Oven)
                          + rowsAt(BasketPlace::OnAgv));

    // Para cargar, en el orden en que toca: la del pedido mas antiguo primero
    std::sort(baskets.begin(), baskets.end(), [](const BasketStatus &a, const BasketStatus &b) {
        return std::pair(a.orderId, a.id) < std::pair(b.orderId, b.id);
    });
    m_storedModel.setRows(rowsAt(BasketPlace::Storage));
    m_ovenModel.setRows(rowsAt(BasketPlace::Oven));

    QList<QVariantMap> slotRows;
    for (const QString &name : stock.slotNames) {
        const bool taken = std::any_of(baskets.cbegin(), baskets.cend(),
                                       [&](const BasketStatus &b) { return b.slot == name; });
        slotRows.append({{"slotName", name}, {"available", !taken}});
    }
    m_slotModel.setRows(slotRows);

    refreshOrders();
}

// --- Pedidos ---

// Donde estan ahora los perfiles de una linea de pedido
QString Production::lineStatus(const OrderStatus &order, const OrderLine &line) const
{
    if (line.delivered >= line.profiles)
        return QStringLiteral("Entregado en lacado");
    QStringList places;
    for (const BasketStatus &b : m_stock.baskets) {
        if (b.orderId == order.id && b.product == line.product && b.profiles > 0)
            places.append(b.place == BasketPlace::Storage ? QStringLiteral("Almacén %1").arg(b.slot)
                                                          : basketPlace(b));
    }
    return places.isEmpty() ? QStringLiteral("Pendiente del horno") : places.join(QStringLiteral(", "));
}

QVariantMap Production::orderRow(const OrderStatus &order) const
{
    QVariantList lines;
    for (const OrderLine &line : order.lines) {
        lines.append(QVariantMap{{"profiles", line.profiles},
                                 {"delivered", line.delivered},
                                 {"product", line.product.text()},
                                 {"status", lineStatus(order, line)}});
    }
    return {{"orderId", order.id},
            {"number", orderNumber(order.id)},
            {"company", order.company},
            {"date", order.date.toString(QStringLiteral("dd/MM/yyyy"))},
            {"done", order.state == OrderState::Done},
            {"stateText", stateText(order.state)},
            {"lines", lines}};
}

void Production::updateOrders(const QList<OrderStatus> &orders)
{
    m_orders = orders;
    std::stable_sort(m_orders.begin(), m_orders.end(), [](const OrderStatus &a, const OrderStatus &b) {
        return (a.state != OrderState::Done) && (b.state == OrderState::Done);
    });
    refreshOrders();
}

void Production::refreshOrders()
{
    QList<QVariantMap> rows;
    const OrderStatus *current = nullptr;
    m_ordersLeft = 0;
    for (const OrderStatus &order : std::as_const(m_orders)) {
        rows.append(orderRow(order));
        m_ordersLeft += order.state != OrderState::Done;
        const bool toSend = std::any_of(order.lines.begin(), order.lines.end(),
                                        [](const OrderLine &l) { return l.sent < l.profiles; });
        if (!current && toSend)
            current = &order;
    }
    m_orderModel.setRows(rows);
    m_currentOrder = current ? orderRow(*current) : QVariantMap{};
    emit changed();
}

// --- Traslados y totales ---

void Production::updateTransfers(const QList<TransferStatus> &transfers)
{
    QList<QVariantMap> rows;
    rows.reserve(transfers.size());
    for (auto it = transfers.crbegin(); it != transfers.crend(); ++it) {
        const QString start = it->start.toString(QStringLiteral("hh:mm"));
        const bool finished = it->end.isValid();
        rows.append({{"transferId", it->id},
                     {"title", QStringLiteral("Cesta #%1 · AGV #%2").arg(it->basketId).arg(it->agvId)},
                     {"route", QStringLiteral("%1 → %2").arg(Agv::zoneText(it->from), Agv::zoneText(it->to))},
                     {"times", finished ? QStringLiteral("%1 – %2 · Duración %3")
                                              .arg(start, it->end.toString(QStringLiteral("hh:mm")),
                                                   AgvModel::formatTime(it->start.msecsTo(it->end) / 1000.0))
                                        : QStringLiteral("En curso desde las %1").arg(start)},
                     {"finished", finished}});
    }
    m_transferModel.setRows(rows);
}

void Production::updateHours(const QList<HourStatus> &hours)
{
    m_total = {};
    m_hours.clear();
    for (const HourStatus &h : hours) {
        m_total.ordersDone += h.ordersDone;
        m_total.basketsLoaded += h.basketsLoaded;
        m_total.basketsUnloaded += h.basketsUnloaded;
        m_total.profilesUnloaded += h.profilesUnloaded;
        m_total.waits += h.waits;
        m_total.waitSeconds += h.waitSeconds;
    }
    for (const HourStatus &h : hours.mid(qMax<qsizetype>(0, hours.size() - ChartHours))) {
        m_hours.append(QVariantMap{{"label", h.hour.toString(QStringLiteral("h 'h'"))},
                                   {"ordersDone", h.ordersDone},
                                   {"basketsLoaded", h.basketsLoaded},
                                   {"profilesUnloaded", h.profilesUnloaded},
                                   {"wait", h.waits ? QVariant(qRound(h.waitSeconds / h.waits)) : QVariant()}});
    }
    emit changed();
}

QString Production::averageWait() const
{
    return m_total.waits ? QStringLiteral("%1 s").arg(qRound(m_total.waitSeconds / m_total.waits))
                         : QStringLiteral("--");
}
