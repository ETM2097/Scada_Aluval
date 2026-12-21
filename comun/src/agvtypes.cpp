#include "agvtypes.h"

QString Product::text() const
{
    return QStringLiteral("Aleación %1 · Perfil %2 · %3 m").arg(alloy, profile).arg(lengthMeters);
}

namespace Agv {

QString stateText(State state, LoadKind load)
{
    switch (state) {
    case State::Idle:          return QStringLiteral("Parado");
    case State::Moving:        return load == LoadKind::None ? QStringLiteral("En ruta")
                                                             : QStringLiteral("Transportando");
    case State::Loading:       return QStringLiteral("Cargando");
    case State::Ready:         return QStringLiteral("En espera");
    case State::Unloading:     return QStringLiteral("Descargando");
    case State::GoingToCharge: return QStringLiteral("Camino a recargar");
    case State::Charging:      return QStringLiteral("Recargando");
    case State::Blocked:       return QStringLiteral("Obstáculo");
    case State::Fault:         return QStringLiteral("Avería");
    case State::Offline:       return QStringLiteral("Sin conexión");
    }
    return {};
}

QString zoneText(Zone zone)
{
    switch (zone) {
    case Zone::None:          return QStringLiteral("--");
    case Zone::OvenLoad:      return QStringLiteral("Salida del horno");
    case Zone::OvenUnload:    return QStringLiteral("Descarga del horno");
    case Zone::StorageLoad:   return QStringLiteral("Almacén");
    case Zone::LacquerQueue:  return QStringLiteral("Cola de lacado");
    case Zone::LacquerUnload: return QStringLiteral("Lacado");
    case Zone::EmptyBaskets:  return QStringLiteral("Cestas vacías");
    case Zone::ChargingDock:  return QStringLiteral("Recarga");
    case Zone::Parking:       return QStringLiteral("Zona de espera");
    }
    return {};
}

Zone stationZone(Station station)
{
    switch (station) {
    case Station::Oven:    return Zone::OvenLoad;
    case Station::Storage: return Zone::StorageLoad;
    case Station::Lacquer: return Zone::LacquerUnload;
    }
    return Zone::None;
}

Zone nextZone(Station station)
{
    switch (station) {
    case Station::Oven:    return Zone::OvenUnload;
    case Station::Storage: return Zone::LacquerQueue;
    case Station::Lacquer: return Zone::EmptyBaskets;
    }
    return Zone::None;
}

}
