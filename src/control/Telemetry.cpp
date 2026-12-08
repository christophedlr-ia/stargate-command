#include "control/Telemetry.hpp"

#include <algorithm>
#include <cmath>

namespace sgc::control {

namespace {
using State = GateController::State;
using Direction = GateController::Direction;

constexpr Telemetry::Info Infos[] = {
    {"ÉNERGIE", "%", 0.f, 100.f, 85.f, 95.f},
    {"TEMPÉRATURE", "°C", 0.f, 120.f, 75.f, 95.f},
    {"STABILITÉ", "%", 0.f, 100.f, 80.f, 60.f},
};
// Response time of each channel toward its target, in seconds.
constexpr float Lag[] = {0.6f, 6.f, 1.2f};
constexpr float Noise[] = {0.8f, 0.15f, 0.6f};
} // namespace

Telemetry::Telemetry(const GateController& controller, const GateSystems& systems, const gate::GateView& gate)
    : m_controller(controller)
    , m_systems(systems)
    , m_gate(gate)
{
}

const Telemetry::Info& Telemetry::info(Channel channel)
{
    return Infos[channel];
}

std::array<float, Telemetry::ChannelCount> Telemetry::targets() const
{
    const bool incoming = m_controller.direction() == Direction::Incoming;
    const bool weakPower = m_systems.hasFault(GateSystems::System::Power);
    const float locked = static_cast<float>(m_controller.lockedCount());

    float energy = 2.f;
    float temperature = 22.f;
    float stability = 0.f;
    switch (m_controller.state()) {
    case State::Idle:
        break;
    case State::Maintenance:
        energy = 12.f;
        temperature = 30.f;
        break;
    case State::Dialing:
    case State::Failing:
        // Each locked chevron draws more power; an incoming call is powered remotely.
        energy = incoming ? 6.f + 2.f * locked : 18.f + 8.f * locked;
        temperature = 32.f + 2.f * locked;
        break;
    case State::Opening:
        energy = incoming ? 30.f : 100.f;
        temperature = 70.f;
        stability = 70.f;
        break;
    case State::Connected: {
        energy = incoming ? 12.f : 72.f;
        temperature = incoming ? 45.f : 62.f;
        // The wormhole weakens during its last five minutes.
        const float remaining = m_controller.remainingTime();
        stability = 98.f - std::max(0.f, (300.f - remaining) / 300.f) * 35.f;
        break;
    }
    case State::Closing:
        energy = 20.f;
        temperature = 50.f;
        stability = 20.f;
        break;
    }
    if (m_gate.iris().state() == gate::Iris::State::Closing || m_gate.iris().state() == gate::Iris::State::Opening)
        energy += 4.f; // hydraulics
    if (weakPower) {
        energy = std::min(energy, 45.f);
        temperature += 18.f; // unstable generator runs hot
        if (stability > 0.f)
            stability -= 25.f;
    }
    return {energy, temperature, stability};
}

void Telemetry::update(float dt)
{
    m_time += dt;
    const auto target = targets();
    std::normal_distribution<float> gauss(0.f, 1.f);
    const bool erratic = m_systems.hasFault(GateSystems::System::Power);
    for (int c = 0; c < ChannelCount; ++c) {
        const float follow = 1.f - std::exp(-dt / Lag[c]);
        float noise = Noise[c] * (erratic ? 4.f : 1.f) * gauss(m_random) * std::sqrt(dt * 60.f) * 0.3f;
        if (c == Stability && target[c] <= 0.f)
            noise = 0.f;
        m_values[c] += (target[c] - m_values[c]) * follow + noise;
        m_values[c] = std::clamp(m_values[c], Infos[c].min, Infos[c].max);
    }

    m_sampleTimer += dt;
    while (m_sampleTimer >= SampleInterval) {
        m_sampleTimer -= SampleInterval;
        for (int c = 0; c < ChannelCount; ++c)
            m_history[c][m_head] = m_values[c];
        m_head = (m_head + 1) % HistorySize;
        m_count = std::min(m_count + 1, HistorySize);
    }
}

std::vector<float> Telemetry::history(Channel channel) const
{
    std::vector<float> samples;
    samples.reserve(m_count);
    const std::size_t start = (m_head + HistorySize - m_count) % HistorySize;
    for (std::size_t i = 0; i < m_count; ++i)
        samples.push_back(m_history[channel][(start + i) % HistorySize]);
    return samples;
}

int Telemetry::level(Channel channel) const
{
    const auto& i = Infos[channel];
    const float v = m_values[channel];
    if (channel == Stability) {
        if (m_controller.state() != State::Connected)
            return 0;
        return v < i.danger ? 2 : v < i.warning ? 1 : 0;
    }
    return v > i.danger ? 2 : v > i.warning ? 1 : 0;
}

} // namespace sgc::control
