#include "audio/GateSounds.hpp"

namespace sgc::audio {

namespace {
using Sfx = AudioEngine::Sfx;
using Loop = AudioEngine::Loop;
using State = control::GateController::State;
using Horizon = gate::EventHorizon::State;
using IrisState = gate::Iris::State;
constexpr int ChevronCount = 9;
} // namespace

GateSounds::GateSounds(AudioEngine& engine, const gate::GateView& gate, const control::GateController& controller)
    : m_engine(engine)
    , m_gate(gate)
    , m_controller(controller)
{
}

int GateSounds::lockedChevrons() const
{
    int locked = 0;
    for (int slot = 0; slot < ChevronCount; ++slot)
        if (m_gate.chevronState(slot) == gate::GateView::ChevronState::Locked)
            ++locked;
    return locked;
}

void GateSounds::update()
{
    const bool rotating = m_gate.isRotating();
    m_engine.setLoop(Loop::RingRoll, rotating);
    if (!rotating && m_rotating)
        m_engine.play(Sfx::RingStop);
    m_rotating = rotating;

    // Chevrons, whether dialing or during a diagnostic.
    const bool engaging = m_gate.isEngaging();
    if (engaging && !m_engaging)
        m_engine.play(Sfx::ChevronEngage);
    m_engaging = engaging;

    const int locked = lockedChevrons();
    if (locked > m_locked)
        m_engine.play(Sfx::ChevronLock);
    m_locked = locked;

    const State state = m_controller.state();
    if (state != m_state && state == State::Failing)
        m_engine.play(Sfx::ChevronFail);
    m_state = state;

    const bool incoming = m_controller.direction() == control::GateController::Direction::Incoming;
    m_engine.setLoop(Loop::Alarm, incoming && (state == State::Dialing || state == State::Opening));

    const Horizon horizon = m_gate.horizon().state();
    if (horizon != m_horizon) {
        if (horizon == Horizon::Opening)
            m_engine.play(Sfx::Kawoosh);
        else if (horizon == Horizon::Closing)
            m_engine.play(Sfx::HorizonClose);
        m_horizon = horizon;
    }
    m_engine.setLoop(Loop::HorizonHum, horizon == Horizon::Open);

    const IrisState iris = m_gate.iris().state();
    if (iris != m_iris && iris == IrisState::Closing)
        m_engine.play(Sfx::IrisClose);
    else if (iris != m_iris && iris == IrisState::Opening)
        m_engine.play(Sfx::IrisOpen);
    m_iris = iris;
}

} // namespace sgc::audio
