#include "networkprotocol.h"

#include <QJsonArray>
#include <QJsonDocument>

namespace Protocol {

namespace {
template<typename T, typename Convert>
QJsonArray toArray(const QList<T> &list, Convert convert)
{
    QJsonArray array;
    for (const T &item : list)
        array.append(convert(item));
    return array;
}

template<typename T, typename Convert>
QList<T> fromArray(const QJsonArray &array, Convert convert)
{
    QList<T> list;
    for (const QJsonValue &value : array)
        list.append(convert(value.toObject()));
    return list;
}

void addProduct(QJsonObject &o, const Product &p)
{
    o["aleacion"] = p.alloy;
    o["perfil"] = p.profile;
    o["longitud"] = p.lengthMeters;
}

Product productFrom(const QJsonObject &o)
{
    return {o["aleacion"].toString(), o["perfil"].toString(), o["longitud"].toInt()};
}
}

QByteArray encode(const QJsonObject &message)
{
    return QJsonDocument(message).toJson(QJsonDocument::Compact) + '\n';
}

QJsonObject decode(const QByteArray &line)
{
    return QJsonDocument::fromJson(line).object();
}

QString dateText(const QDateTime &date)
{
    return date.isValid() ? date.toString(Qt::ISODateWithMs) : QString();
}

QDateTime dateFrom(const QJsonValue &value)
{
    return QDateTime::fromString(value.toString(), Qt::ISODateWithMs);
}

// --- AGV y puestos ---

QJsonObject toJson(const AgvStatus &s, bool connected)
{
    QJsonObject load{{"tipo", int(s.load.kind)}, {"cesta", s.load.basketId}, {"perfiles", s.load.profiles}};
    addProduct(load, s.load.product);
    return {{"id", s.id},
            {"conectado", connected},
            {"estado", int(s.state)},
            {"bateria", s.battery},
            {"zona", int(s.zone)},
            {"destino", int(s.destination)},
            {"metrosRestantes", s.remainingMeters},
            {"segundosRestantes", s.etaSeconds},
            {"obstaculo", s.obstacleDetected},
            {"recargaPedida", s.chargeRequested},
            {"causaAveria", s.faultCause},
            {"carga", load}};
}

AgvStatus agvFromJson(const QJsonObject &o)
{
    AgvStatus s;
    s.id = o["id"].toInt();
    s.state = Agv::State(o["estado"].toInt());
    s.battery = o["bateria"].toDouble();
    s.zone = Agv::Zone(o["zona"].toInt());
    s.destination = Agv::Zone(o["destino"].toInt());
    s.remainingMeters = o["metrosRestantes"].toDouble();
    s.etaSeconds = o["segundosRestantes"].toDouble();
    s.obstacleDetected = o["obstaculo"].toBool();
    s.chargeRequested = o["recargaPedida"].toBool();
    s.faultCause = o["causaAveria"].toString();
    const QJsonObject load = o["carga"].toObject();
    s.load.kind = Agv::LoadKind(load["tipo"].toInt());
    s.load.basketId = load["cesta"].toInt();
    s.load.profiles = load["perfiles"].toInt();
    s.load.product = productFrom(load);
    return s;
}

QJsonObject toJson(const CallStatus &s)
{
    return {{"fase", int(s.phase)}, {"agv", s.agvId}, {"segundosRestantes", s.etaSeconds}, {"detenido", s.stopped}};
}

CallStatus callFromJson(const QJsonObject &o)
{
    CallStatus s;
    s.phase = Agv::CallPhase(o["fase"].toInt());
    s.agvId = o["agv"].toInt();
    s.etaSeconds = o["segundosRestantes"].toDouble();
    s.stopped = o["detenido"].toBool();
    return s;
}

// --- Listas ---

QJsonValue toJson(const StockStatus &stock)
{
    QJsonObject root;
    root["ubicaciones"] = QJsonArray::fromStringList(stock.slotNames);
    root["capacidadCesta"] = stock.basketCapacity;
    root["cestas"] = toArray(stock.baskets, [](const BasketStatus &b) {
        QJsonObject o{{"id", b.id},          {"pedido", b.orderId},    {"perfiles", b.profiles},
                      {"lugar", int(b.place)}, {"ubicacion", b.slot}, {"agv", b.agvId}};
        addProduct(o, b.product);
        return o;
    });
    return root;
}

StockStatus stockFromJson(const QJsonValue &json)
{
    const QJsonObject root = json.toObject();
    StockStatus stock;
    for (const QJsonValue &name : root["ubicaciones"].toArray())
        stock.slotNames.append(name.toString());
    stock.basketCapacity = root["capacidadCesta"].toInt();
    stock.baskets = fromArray<BasketStatus>(root["cestas"].toArray(), [](const QJsonObject &o) {
        BasketStatus b;
        b.id = o["id"].toInt();
        b.orderId = o["pedido"].toInt();
        b.product = productFrom(o);
        b.profiles = o["perfiles"].toInt();
        b.place = Agv::BasketPlace(o["lugar"].toInt());
        b.slot = o["ubicacion"].toString();
        b.agvId = o["agv"].toInt();
        return b;
    });
    return stock;
}

QJsonValue toJson(const QList<OrderStatus> &orders)
{
    return toArray(orders, [](const OrderStatus &order) {
        return QJsonObject{{"id", order.id},
                           {"empresa", order.company},
                           {"fecha", order.date.toString(Qt::ISODate)},
                           {"estado", int(order.state)},
                           {"lineas", toArray(order.lines, [](const OrderLine &line) {
                                QJsonObject o{{"pedidos", line.profiles},
                                              {"enviados", line.sent},
                                              {"entregados", line.delivered}};
                                addProduct(o, line.product);
                                return o;
                            })}};
    });
}

QList<OrderStatus> ordersFromJson(const QJsonValue &json)
{
    return fromArray<OrderStatus>(json.toArray(), [](const QJsonObject &o) {
        OrderStatus order;
        order.id = o["id"].toInt();
        order.company = o["empresa"].toString();
        order.date = QDate::fromString(o["fecha"].toString(), Qt::ISODate);
        order.state = Agv::OrderState(o["estado"].toInt());
        order.lines = fromArray<OrderLine>(o["lineas"].toArray(), [](const QJsonObject &l) {
            return OrderLine{productFrom(l), l["pedidos"].toInt(), l["enviados"].toInt(),
                             l["entregados"].toInt()};
        });
        return order;
    });
}

QJsonValue toJson(const QList<TransferStatus> &transfers)
{
    return toArray(transfers, [](const TransferStatus &t) {
        return QJsonObject{{"id", t.id},           {"cesta", t.basketId},      {"agv", t.agvId},
                           {"origen", int(t.from)}, {"destino", int(t.to)},
                           {"inicio", dateText(t.start)}, {"fin", dateText(t.end)}};
    });
}

QList<TransferStatus> transfersFromJson(const QJsonValue &json)
{
    return fromArray<TransferStatus>(json.toArray(), [](const QJsonObject &o) {
        TransferStatus t;
        t.id = o["id"].toInt();
        t.basketId = o["cesta"].toInt();
        t.agvId = o["agv"].toInt();
        t.from = Agv::Zone(o["origen"].toInt());
        t.to = Agv::Zone(o["destino"].toInt());
        t.start = dateFrom(o["inicio"]);
        t.end = dateFrom(o["fin"]);
        return t;
    });
}

QJsonValue toJson(const QList<HourStatus> &hours)
{
    return toArray(hours, [](const HourStatus &h) {
        return QJsonObject{{"hora", dateText(h.hour)},
                           {"pedidosTerminados", h.ordersDone},
                           {"cestasCargadas", h.basketsLoaded},
                           {"cestasDescargadas", h.basketsUnloaded},
                           {"perfilesDescargados", h.profilesUnloaded},
                           {"esperas", h.waits},
                           {"segundosEspera", h.waitSeconds}};
    });
}

QList<HourStatus> hoursFromJson(const QJsonValue &json)
{
    return fromArray<HourStatus>(json.toArray(), [](const QJsonObject &o) {
        HourStatus h;
        h.hour = dateFrom(o["hora"]);
        h.ordersDone = o["pedidosTerminados"].toInt();
        h.basketsLoaded = o["cestasCargadas"].toInt();
        h.basketsUnloaded = o["cestasDescargadas"].toInt();
        h.profilesUnloaded = o["perfilesDescargados"].toInt();
        h.waits = o["esperas"].toInt();
        h.waitSeconds = o["segundosEspera"].toDouble();
        return h;
    });
}

QJsonValue toJson(const QList<Alarm> &alarms)
{
    return toArray(alarms, [](const Alarm &a) {
        return QJsonObject{{"clave", a.key},          {"agv", a.agvId},        {"gravedad", a.priority},
                           {"titulo", a.title},       {"causa", a.cause},      {"lugar", a.location},
                           {"accion", a.action},      {"hora", dateText(a.time)}, {"obstaculo", a.isObstacle},
                           {"soloTecnico", a.technicianOnly}, {"activa", a.active},      {"reconocida", a.acknowledged}};
    });
}

QList<Alarm> alarmsFromJson(const QJsonValue &json)
{
    return fromArray<Alarm>(json.toArray(), [](const QJsonObject &o) {
        Alarm a;
        a.key = o["clave"].toString();
        a.agvId = o["agv"].toInt();
        a.priority = o["gravedad"].toInt();
        a.title = o["titulo"].toString();
        a.cause = o["causa"].toString();
        a.location = o["lugar"].toString();
        a.action = o["accion"].toString();
        a.time = dateFrom(o["hora"]);
        a.isObstacle = o["obstaculo"].toBool();
        a.technicianOnly = o["soloTecnico"].toBool();
        a.active = o["activa"].toBool();
        a.acknowledged = o["reconocida"].toBool();
        return a;
    });
}
}
