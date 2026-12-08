#pragma once

#include "audio/AudioEngine.hpp"
#include "control/GateController.hpp"
#include "gate/GateView.hpp"

namespace sgc::audio {

/// Turns what happens to the gate into sounds by watching its state every
/// frame: ring rotation, chevrons locking, the event horizon, the iris and
/// the incoming activation alarm.
class GateSounds {
public:
    GateSounds(AudioEngine& engine, const gate::GateView& gate, const control::GateController& controller);

    void update();

private:
    [[nodiscard]] int lockedChevrons() const;

    AudioEngine& m_engine;
    const gate::GateView& m_gate;
    const control::GateController& m_controller;
    int m_locked = 0;
    bool m_engaging = false;
    bool m_rotating = false;
    control::GateController::State m_state = control::GateController::State::Idle;
    gate::EventHorizon::State m_horizon = gate::EventHorizon::State::Closed;
    gate::Iris::State m_iris = gate::Iris::State::Open;
};

} // namespace sgc::audio
