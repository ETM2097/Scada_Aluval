#pragma once

#include "agvtypes.h"

#include <QList>
#include <optional>

// Maquina de estados de un AGV. No sabe nada de tiempos, distancias ni pantallas:
// solo decide si un evento es valido en el estado actual y a que estado lleva.
class AgvStateMachine
{
public:
    enum class Event {
        Dispatch,         // Mandado a una zona
        DispatchToCharge, // Mandado a recargar
        Arrive,           // Llega a una zona donde no hay que hacer nada
        ArriveToLoad,     // Llega a una zona de carga
        ArriveToUnload,   // Llega a una zona de descarga
        ArriveAndHold,    // Llega con cesta a una zona de espera
        LoadDone,
        ProfilesRemoved,  // Perfiles descargados: se queda con la cesta vacia
        UnloadDone,       // Cesta descargada: se queda libre
        ChargeDone,
        ObstacleDetected,
        ObstacleCleared,
        FaultDetected,
        FaultRepaired
    };

    Agv::State state() const { return m_state; }

    // Estado al que volvera cuando se resuelvan el obstaculo o la averia.
    // Si no hay ninguna interrupcion coincide con state().
    Agv::State baseState() const { return m_interrupted.isEmpty() ? m_state : m_interrupted.first(); }

    // Devuelve false, sin cambiar nada, si el evento no es valido en este estado
    bool handle(Event event);

private:
    static std::optional<Agv::State> next(Agv::State state, Event event);
    bool interrupt(Agv::State state);
    bool resume();

    Agv::State m_state = Agv::State::Idle;
    // Estados interrumpidos, del mas antiguo al mas reciente. Es una pila porque un
    // AGV detenido por un obstaculo puede ademas averiarse: al repararlo debe volver
    // a "detenido por obstaculo", no ponerse en marcha.
    QList<Agv::State> m_interrupted;
};
