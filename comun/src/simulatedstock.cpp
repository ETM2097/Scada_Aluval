#include "simulatedstock.h"

#include <algorithm>
#include <iterator>

using Agv::BasketPlace;
using Agv::OrderState;

namespace {
// Datos inventados, salvo los dos primeros pedidos, que son los de la memoria
constexpr int InitialOrders = 8;  // Los de la jornada
constexpr int MinOpenOrders = 4;  // Si quedan menos, entra otro
constexpr int InitialStored = 5;  // Cestas que ya estan en el almacen al empezar

struct OrderTemplate
{
    QString company;
    QList<OrderLine> lines;
};

const Product A342{QStringLiteral("A342"), QStringLiteral("2105"), 6};
const Product A203{QStringLiteral("A203"), QStringLiteral("3948"), 7};
const Product A118{QStringLiteral("A118"), QStringLiteral("1204"), 6};

const QList<OrderTemplate> &templates()
{
    static const QList<OrderTemplate> list{
        {QStringLiteral("Ventanas Sergio S.A."), {{A342, 60}, {A203, 40}}},
        {QStringLiteral("Carpintería metálica Félix S.L."), {{A342, 30}, {A203, 20}}},
        {QStringLiteral("Cerramientos Levante S.L."), {{A118, 100}}},
        {QStringLiteral("Aluminios Turia S.A."), {{A203, 50}, {A118, 30}}},
        {QStringLiteral("Persianas Albufera S.L."), {{A342, 90}}},
        {QStringLiteral("Talleres Marina Alta S.L."), {{A118, 45}, {A342, 25}}},
    };
    return list;
}
}

SimulatedStock::SimulatedStock(QDate today)
    : m_today(today)
{
    for (const QString row : {QStringLiteral("A"), QStringLiteral("B")}) {
        for (int i = 1; i <= 5; ++i)
            m_slotNames.append(row + QString::number(i));
    }

    const QDate dates[] = {QDate(2026, 11, 19), QDate(2026, 12, 1)};
    for (int i = 0; i < InitialOrders; ++i)
        addOrder(i < int(std::size(dates)) ? dates[i] : today);

    for (const OrderStatus &o : std::as_const(m_orders)) {
        for (const OrderLine &line : o.lines) {
            if (m_baskets.size() < InitialStored)
                addBasket(o, line, qMin(line.profiles, BasketCapacity), BasketPlace::Storage, firstFreeSlot());
        }
    }
    replenish();
}

StockStatus SimulatedStock::status() const
{
    return {m_slotNames, m_baskets, BasketCapacity};
}

// --- Consultas ---

OrderStatus *SimulatedStock::order(int orderId)
{
    const auto it = std::find_if(m_orders.begin(), m_orders.end(),
                                 [=](const OrderStatus &o) { return o.id == orderId; });
    return it == m_orders.end() ? nullptr : &*it;
}

OrderLine *SimulatedStock::lineOf(const BasketStatus &basket)
{
    OrderStatus *o = order(basket.orderId);
    if (!o)
        return nullptr;
    const auto it = std::find_if(o->lines.begin(), o->lines.end(),
                                 [&](const OrderLine &l) { return l.product == basket.product; });
    return it == o->lines.end() ? nullptr : &*it;
}

BasketStatus *SimulatedStock::basket(int basketId)
{
    return const_cast<BasketStatus *>(std::as_const(*this).find(basketId));
}

const BasketStatus *SimulatedStock::find(int basketId) const
{
    const auto it = std::find_if(m_baskets.begin(), m_baskets.end(),
                                 [=](const BasketStatus &b) { return b.id == basketId; });
    return it == m_baskets.end() ? nullptr : &*it;
}

const BasketStatus *SimulatedStock::firstAt(BasketPlace place) const
{
    const BasketStatus *first = nullptr;
    for (const BasketStatus &b : m_baskets) {
        if (b.place == place
            && (!first || std::pair(b.orderId, b.id) < std::pair(first->orderId, first->id)))
            first = &b;
    }
    return first;
}

bool SimulatedStock::isFreeSlot(const QString &slot) const
{
    return m_slotNames.contains(slot)
           && std::none_of(m_baskets.begin(), m_baskets.end(),
                           [&](const BasketStatus &b) { return b.slot == slot; });
}

QString SimulatedStock::firstFreeSlot() const
{
    for (const QString &slot : m_slotNames) {
        if (isFreeSlot(slot))
            return slot;
    }
    return {};
}

int SimulatedStock::freeSlots() const
{
    return int(std::count_if(m_slotNames.begin(), m_slotNames.end(),
                             [this](const QString &slot) { return isFreeSlot(slot); }));
}

int SimulatedStock::onTheWayToStorage() const
{
    return int(std::count_if(m_baskets.begin(), m_baskets.end(), [](const BasketStatus &b) {
        return b.place == BasketPlace::OnAgv && !b.toLacquer;
    }));
}

// --- Movimientos ---

void SimulatedStock::load(int basketId, int agvId, int profiles, bool toLacquer)
{
    BasketStatus *b = basket(basketId);
    if (!b)
        return;
    b->place = BasketPlace::OnAgv;
    b->agvId = agvId;
    b->profiles = profiles;
    b->slot.clear();
    b->toLacquer = toLacquer;
    if (toLacquer) {
        if (OrderLine *line = lineOf(*b))
            line->sent += profiles;
        if (OrderStatus *o = order(b->orderId))
            o->state = OrderState::InProgress;
    }
    replenish();
}

void SimulatedStock::store(int basketId, const QString &slot)
{
    if (BasketStatus *b = basket(basketId)) {
        b->place = BasketPlace::Storage;
        b->agvId = 0;
        b->slot = slot;
        b->toLacquer = false;
    }
}

bool SimulatedStock::deliver(int basketId)
{
    BasketStatus *b = basket(basketId);
    if (!b)
        return false;
    if (OrderLine *line = lineOf(*b))
        line->delivered += b->profiles;
    b->profiles = 0;

    OrderStatus *o = order(b->orderId);
    if (!o || o->state == OrderState::Done
        || std::any_of(o->lines.begin(), o->lines.end(),
                       [](const OrderLine &l) { return l.delivered < l.profiles; }))
        return false;
    o->state = OrderState::Done;
    replenish();
    return true;
}

void SimulatedStock::remove(int basketId)
{
    m_baskets.removeIf([=](const BasketStatus &b) { return b.id == basketId; });
}

void SimulatedStock::startDay(QDate today)
{
    m_today = today;
    m_orders.removeIf([](const OrderStatus &o) { return o.state == OrderState::Done; });
}

// --- Generacion ---

void SimulatedStock::addOrder(QDate date)
{
    const OrderTemplate &t = templates().at(m_lastOrder % templates().size());
    OrderStatus o;
    o.id = ++m_lastOrder;
    o.company = t.company;
    o.date = date;
    o.lines = t.lines;
    m_orders.append(o);
}

void SimulatedStock::addBasket(const OrderStatus &order, const OrderLine &line, int profiles,
                               BasketPlace place, const QString &slot)
{
    BasketStatus b;
    b.id = ++m_lastBasket;
    b.orderId = order.id;
    b.product = line.product;
    b.profiles = profiles;
    b.place = place;
    b.slot = slot;
    m_baskets.append(b);
}

// Perfiles de una linea que ya estan enviados o metidos en alguna cesta
int SimulatedStock::planned(const OrderStatus &order, const OrderLine &line) const
{
    int total = line.sent;
    for (const BasketStatus &b : m_baskets) {
        const bool sent = b.place == BasketPlace::OnAgv && b.toLacquer;
        if (!sent && b.orderId == order.id && b.product == line.product)
            total += b.profiles;
    }
    return total;
}

void SimulatedStock::replenish()
{
    const auto open = std::count_if(m_orders.begin(), m_orders.end(), [](const OrderStatus &o) {
        return o.state != OrderState::Done;
    });
    for (auto i = open; i < MinOpenOrders; ++i)
        addOrder(m_today);

    // El horno saca lo que falta del pedido mas antiguo. Si en una cesta habia menos
    // perfiles de los previstos, lo que falta vuelve a salir en otra
    while (!firstAt(BasketPlace::Oven)) {
        for (const OrderStatus &o : std::as_const(m_orders)) {
            for (const OrderLine &line : o.lines) {
                const int left = line.profiles - planned(o, line);
                if (left > 0) {
                    addBasket(o, line, qMin(left, BasketCapacity), BasketPlace::Oven, {});
                    return;
                }
            }
        }
        addOrder(m_today); // Todo esta ya en cestas
    }
}
