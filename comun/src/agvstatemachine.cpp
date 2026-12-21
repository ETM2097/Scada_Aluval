#include "agvstatemachine.h"

using Agv::State;

std::optional<State> AgvStateMachine::next(State state, Event event)
{
    switch (state) {
    case State::Idle:
        if (event == Event::Dispatch)         return State::Moving;
        if (event == Event::DispatchToCharge) return State::GoingToCharge;
        break;
    case State::Moving:
        if (event == Event::Arrive)         return State::Idle;
        if (event == Event::ArriveToLoad)   return State::Loading;
        if (event == Event::ArriveToUnload) return State::Unloading;
        if (event == Event::ArriveAndHold)  return State::Ready;
        break;
    case State::Loading:
        if (event == Event::LoadDone) return State::Ready;
        break;
    case State::Ready:
        if (event == Event::Dispatch) return State::Moving;
        break;
    case State::Unloading:
        if (event == Event::ProfilesRemoved) return State::Ready;
        if (event == Event::UnloadDone)      return State::Idle;
        break;
    case State::GoingToCharge:
        if (event == Event::Arrive) return State::Charging;
        break;
    case State::Charging:
        if (event == Event::ChargeDone) return State::Idle;
        if (event == Event::Dispatch)   return State::Moving;
        break;
    case State::Blocked:
    case State::Fault:
    case State::Offline:
        break;
    }
    return std::nullopt;
}

bool AgvStateMachine::handle(Event event)
{
    switch (event) {
    case Event::ObstacleDetected:
        return (m_state == State::Moving || m_state == State::GoingToCharge)
               && interrupt(State::Blocked);
    case Event::ObstacleCleared:
        return m_state == State::Blocked && resume();
    case Event::FaultDetected:
        return m_state != State::Fault && interrupt(State::Fault);
    case Event::FaultRepaired:
        return m_state == State::Fault && resume();
    default:
        break;
    }

    const auto target = next(m_state, event);
    if (!target)
        return false;
    m_state = *target;
    return true;
}

bool AgvStateMachine::interrupt(State state)
{
    m_interrupted.append(m_state);
    m_state = state;
    return true;
}

bool AgvStateMachine::resume()
{
    m_state = m_interrupted.takeLast();
    return true;
}
