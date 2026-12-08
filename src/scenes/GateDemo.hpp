#pragma once

#include "gate/GateView.hpp"

#include <cstddef>
#include <functional>
#include <random>
#include <string>
#include <vector>

namespace sgc {

/// Temporary demonstration of the gate renderer: dials a random 7-symbol
/// address (rotation, chevron locks) and opens the vortex.
/// To be replaced by the real dialing sequence of feature F2.
class GateDemo {
public:
    explicit GateDemo(gate::GateView& gate);

    void start();
    void reset();
    void update(float dt);

    [[nodiscard]] bool isRunning() const { return m_phase != Phase::Idle; }

    void setOnMessage(std::function<void(const std::string&)> callback) { m_onMessage = std::move(callback); }

private:
    enum class Phase { Idle, Rotate, Rotating, Engaging, Pause, Opening };

    void message(const std::string& text);

    gate::GateView& m_gate;
    std::mt19937 m_random{std::random_device{}()};
    std::vector<int> m_address;
    std::size_t m_index = 0;
    Phase m_phase = Phase::Idle;
    float m_timer = 0.f;
    std::function<void(const std::string&)> m_onMessage;
};

} // namespace sgc
