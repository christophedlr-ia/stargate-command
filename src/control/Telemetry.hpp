#pragma once

#include "control/GateController.hpp"
#include "control/GateSystems.hpp"
#include "gate/GateView.hpp"

#include <array>
#include <random>
#include <string>
#include <vector>

namespace sgc::control {

/// Simulated gate telemetry derived from the gate state, with a sliding
/// history for the real-time curves.
class Telemetry {
public:
    enum Channel { Energy, Temperature, Stability, ChannelCount };

    struct Info {
        const char* label; // French, UTF-8
        const char* unit;
        float min;
        float max;
        float warning; // value above which (or below, for stability) it is a concern
        float danger;
    };

    static constexpr std::size_t HistorySize = 240;
    static constexpr float SampleInterval = 0.25f; // 60 s of history

    Telemetry(const GateController& controller, const GateSystems& systems, const gate::GateView& gate);

    void update(float dt);

    [[nodiscard]] static const Info& info(Channel channel);
    [[nodiscard]] float value(Channel channel) const { return m_values[channel]; }
    /// Oldest first; fewer than HistorySize samples at startup.
    [[nodiscard]] std::vector<float> history(Channel channel) const;
    /// 0 normal, 1 warning, 2 danger.
    [[nodiscard]] int level(Channel channel) const;

private:
    [[nodiscard]] std::array<float, ChannelCount> targets() const;

    const GateController& m_controller;
    const GateSystems& m_systems;
    const gate::GateView& m_gate;
    std::array<float, ChannelCount> m_values{2.f, 22.f, 0.f};
    std::array<std::array<float, HistorySize>, ChannelCount> m_history{};
    std::size_t m_head = 0;  // next sample slot
    std::size_t m_count = 0; // samples stored
    float m_sampleTimer = 0.f;
    float m_time = 0.f;
    std::mt19937 m_random{std::random_device{}()};
};

} // namespace sgc::control
