#pragma once

#include "agvtypes.h"
#include "alarm.h"

#include <QByteArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QList>

// Mensajes entre el servidor y las pantallas. Lo comparten los dos: si se cambia algo aqui,
// cambian los dos a la vez.
//
// Por TCP, un mensaje por linea, en JSON. El campo "tipo" dice que es:
//   Servidor -> pantallas
//     estado        cada medio segundo: hora de la planta, AGV y puestos
//     almacen, pedidos, traslados, horas, alarmas   la lista completa, al conectarse y cuando cambia
//     rechazo       la orden no se ha cumplido ("motivo"). Solo a la pantalla que la mando
//     zonaOcupada   la zona de destino esta ocupada ("zona"). Solo a la pantalla que la mando
//   Pantallas -> servidor
//     llamar, finalizarCarga, recargar, reanudar, reconocer   las ordenes de AgvBackend
namespace Protocol {

constexpr quint16 DefaultPort = 4850;
constexpr qint64 MaxLine = 1024 * 1024; // Bytes. Una linea mas larga es un error

QByteArray encode(const QJsonObject &message); // Con el salto de linea final
QJsonObject decode(const QByteArray &line);   // Vacio si no es JSON

// "conectado" es falso si el servidor ha perdido la comunicacion con el AGV: los demas
// datos son entonces los ultimos que se supieron
QJsonObject toJson(const AgvStatus &status, bool connected);
AgvStatus agvFromJson(const QJsonObject &o);
QJsonObject toJson(const CallStatus &status);
CallStatus callFromJson(const QJsonObject &o);

QJsonValue toJson(const StockStatus &stock);
QJsonValue toJson(const QList<OrderStatus> &orders);
QJsonValue toJson(const QList<TransferStatus> &transfers);
QJsonValue toJson(const QList<HourStatus> &hours);
QJsonValue toJson(const QList<Alarm> &alarms);
StockStatus stockFromJson(const QJsonValue &json);
QList<OrderStatus> ordersFromJson(const QJsonValue &json);
QList<TransferStatus> transfersFromJson(const QJsonValue &json);
QList<HourStatus> hoursFromJson(const QJsonValue &json);
QList<Alarm> alarmsFromJson(const QJsonValue &json);

QString dateText(const QDateTime &date);
QDateTime dateFrom(const QJsonValue &value);
}
