#pragma once

#include <QDateTime>
#include <QList>
#include <QObject>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

// Tipos compartidos entre el simulador, el servidor y las pantallas.
namespace Agv {
Q_NAMESPACE
QML_NAMED_ELEMENT(Agv)

enum class State {
    Idle,          // Parado y sin cesta
    Moving,        // En ruta, con o sin cesta
    Loading,       // Le estan cargando una cesta
    Ready,         // Con cesta, esperando a que lo manden a otra zona
    Unloading,     // Descargando
    GoingToCharge, // Yendo a recargar la bateria
    Charging,      // Recargando la bateria
    Blocked,       // Detenido por un obstaculo
    Fault,         // Averia
    Offline        // Sin comunicacion. Lo decide la pantalla, no el AGV
};
Q_ENUM_NS(State)

enum class Zone {
    None,
    OvenLoad,      // Carga de cestas a la salida del horno
    OvenUnload,    // Descarga de las cestas que vienen del horno
    StorageLoad,   // Carga de cestas con perfiles en el almacen
    LacquerQueue,  // Cola de lacado
    LacquerUnload, // Descarga de perfiles en lacado
    EmptyBaskets,  // Descarga de cestas vacias
    ChargingDock,  // Recarga de baterias
    Parking        // Espera de los AGV libres
};
Q_ENUM_NS(Zone)

// Puestos desde los que un operario llama a un AGV (un boton por puesto)
enum class Station { Oven, Storage, Lacquer };
Q_ENUM_NS(Station)

// Situacion de la llamada de un puesto
enum class CallPhase {
    Free,       // No hay AGV ni llamada
    Pending,    // Llamada hecha, esperando un AGV libre
    OnWay,      // AGV asignado y en camino
    AwaitingLoad, // AGV en la zona: falta cargar la cesta e introducir los bultos
    Working,    // AGV en la zona, descargando
    ReadyToSend, // AGV en la zona, listo para mandarlo a la siguiente
    AwaitingStore // Solo horno: el AGV ha llegado al almacen y falta confirmar la ubicacion
};
Q_ENUM_NS(CallPhase)

enum class LoadKind { None, FullBasket, EmptyBasket };
Q_ENUM_NS(LoadKind)

enum class BasketPlace { Oven, Storage, OnAgv };
Q_ENUM_NS(BasketPlace)

enum class OrderState { Waiting, InProgress, Done };
Q_ENUM_NS(OrderState)

QString stateText(State state, LoadKind load);
QString zoneText(Zone zone);

Zone stationZone(Station station); // Zona a la que llama el puesto
Zone nextZone(Station station);    // Zona a la que se manda el AGV despues

constexpr double LowBattery = 20.0; // % Umbral de la alarma de bateria baja
}

struct Product
{
    QString alloy;
    QString profile;
    int lengthMeters = 0;

    QString text() const; // "Aleación A342 · Perfil 2105 · 6 m"
    bool operator==(const Product &other) const
    {
        return alloy == other.alloy && profile == other.profile && lengthMeters == other.lengthMeters;
    }
};

struct AgvLoad
{
    Agv::LoadKind kind = Agv::LoadKind::None;
    int basketId = 0;
    int profiles = 0;
    Product product;
};

// Lo que se sabe de un AGV en un instante.
struct AgvStatus
{
    int id = 0;
    Agv::State state = Agv::State::Idle;
    double battery = 0.0;                 // %
    AgvLoad load;
    Agv::Zone zone = Agv::Zone::None;        // Zona actual, o de origen si esta en ruta
    Agv::Zone destination = Agv::Zone::None; // None si no esta en ruta
    double remainingMeters = 0.0;
    double etaSeconds = -1.0;             // Fin de la accion en curso. -1 = desconocido
    bool obstacleDetected = false;        // Lectura del sensor de obstaculos
    bool chargeRequested = false;         // Ira a recargar cuando quede libre
    QString faultCause;
};

struct CallStatus
{
    Agv::CallPhase phase = Agv::CallPhase::Free;
    int agvId = 0;
    double etaSeconds = -1.0;
    bool stopped = false; // El AGV asignado esta detenido por obstaculo o averia
};

struct OrderLine
{
    Product product;
    int profiles = 0;  // Pedidos
    int sent = 0;      // Enviados a lacado
    int delivered = 0; // Descargados en lacado
};

struct OrderStatus
{
    int id = 0;
    QString company;
    QDate date;
    Agv::OrderState state = Agv::OrderState::Waiting;
    QList<OrderLine> lines;
};

struct BasketStatus
{
    int id = 0;
    int orderId = 0;
    Product product;
    int profiles = 0;  // Bultos contados al cargarla, o previstos si aun no se ha cargado
    Agv::BasketPlace place = Agv::BasketPlace::Oven;
    QString slot;      // Ubicacion del almacen que ocupa (la confirma el operario al guardarla)
    int agvId = 0;     // Solo si la lleva un AGV
    bool toLacquer = false; // Solo si la lleva un AGV: va a lacado, no al almacen
};

struct StockStatus
{
    QStringList slotNames; // Todas las ubicaciones del almacen
    QList<BasketStatus> baskets;
    int basketCapacity = 0; // Perfiles que caben en una cesta
};

// Viaje de un AGV con una cesta
struct TransferStatus
{
    int id = 0;
    int basketId = 0;
    int agvId = 0;
    Agv::Zone from = Agv::Zone::None;
    Agv::Zone to = Agv::Zone::None;
    QDateTime start;
    QDateTime end; // No valida mientras esta en curso
};

// Lo hecho en una hora de reloj
struct HourStatus
{
    QDateTime hour;
    int ordersDone = 0;
    int basketsLoaded = 0;
    int basketsUnloaded = 0;
    int profilesUnloaded = 0;
    int waits = 0;            // Veces que lacado ha esperado a un AGV
    double waitSeconds = 0.0; // Suma de esas esperas
};

Q_DECLARE_METATYPE(AgvStatus)
Q_DECLARE_METATYPE(CallStatus)
