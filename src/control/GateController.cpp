#include "control/GateController.hpp"

#include "gate/Glyphs.hpp"

namespace sgc::control {

using namespace dial;

namespace {
constexpr float PauseBetweenChevrons = 0.35f;
constexpr float FailureDelay = 0.8f; // pause before the chevrons release after a failure
} // namespace

GateController::GateController(gate::GateView& gate)
    : m_gate(gate)
{
}

void GateController::setState(State state)
{
    if (state == m_state)
        return;
    m_state = state;
    if (m_onStateChanged)
        m_onStateChanged(m_state, m_direction);
}

std::string GateController::describe(State state, Direction direction)
{
    switch (state) {
    case State::Idle:
        return "AU REPOS";
    case State::Dialing:
        return direction == Direction::Incoming ? "ACTIVATION ENTRANTE" : "NUMÉROTATION";
    case State::Failing:
        return "ÉCHEC DU VERROUILLAGE";
    case State::Opening:
        return "OUVERTURE DU VORTEX";
    case State::Connected:
        return direction == Direction::Incoming ? "VORTEX ENTRANT" : "VORTEX SORTANT";
    case State::Closing:
        return "FERMETURE";
    }
    return {};
}

void GateController::message(const std::string& text, Severity severity)
{
    if (m_onMessage)
        m_onMessage(text, severity);
}

bool GateController::dial(const Address& address)
{
    if (m_state != State::Idle) {
        message("La porte est déjà en service", Severity::Warning);
        return false;
    }
    if (const AddressError error = validate(address); error != AddressError::None) {
        message(dial::describe(error), Severity::Error);
        return false;
    }

    m_address = address;
    const Destination* destination = m_resolver ? m_resolver(address) : nullptr;
    m_destination = destination ? std::optional<Destination>(*destination) : std::nullopt;
    m_index = 0;
    m_locked = 0;
    m_step = Step::Rotate;
    m_direction = Direction::Outgoing;
    m_gate.resetChevrons();
    setState(State::Dialing);
    message("Séquence de numérotation engagée");
    return true;
}

void GateController::abort()
{
    switch (m_state) {
    case State::Idle:
    case State::Closing:
        break;
    case State::Dialing:
    case State::Failing:
        m_gate.stopRotation();
        m_gate.resetChevrons();
        m_locked = 0;
        setState(State::Idle);
        message("Numérotation interrompue", Severity::Warning);
        break;
    case State::Opening:
    case State::Connected:
        m_gate.horizon().close();
        setState(State::Closing);
        message("Coupure du vortex");
        break;
    }
}

void GateController::finish(const std::string& text, Severity severity)
{
    m_gate.resetChevrons();
    m_locked = 0;
    m_destination.reset();
    setState(State::Idle);
    message(text, severity);
}

void GateController::update(float dt)
{
    switch (m_state) {
    case State::Idle:
        break;
    case State::Dialing:
        updateDialing(dt);
        break;
    case State::Failing:
        // Wait for the master chevron to fall back, then release everything.
        if (m_gate.isEngaging())
            break;
        m_timer -= dt;
        if (m_timer <= 0.f)
            finish("Chevron " + std::to_string(m_address.size())
                       + " non verrouillé : aucune porte ne répond à cette adresse",
                   Severity::Error);
        break;
    case State::Opening:
        if (m_gate.horizon().state() == gate::EventHorizon::State::Open) {
            m_remaining = MaxConnectionTime;
            setState(State::Connected);
            message("Vortex établi avec " + m_destination->name, Severity::Success);
        }
        break;
    case State::Connected:
        m_remaining -= dt * m_timeScale;
        if (m_remaining <= 0.f) {
            m_remaining = 0.f;
            m_gate.horizon().close();
            setState(State::Closing);
            message("Durée maximale de 38 minutes atteinte : fermeture du vortex", Severity::Warning);
        }
        break;
    case State::Closing:
        if (!m_gate.horizon().isActive())
            finish("Vortex fermé", Severity::Info);
        break;
    }
}

void GateController::updateDialing(float dt)
{
    const auto length = static_cast<int>(m_address.size());
    const bool last = m_index + 1 == m_address.size();

    switch (m_step) {
    case Step::Rotate: {
        // The ring changes direction for each symbol.
        const auto direction = m_index % 2 == 0 ? gate::GateView::Direction::CounterClockwise
                                                : gate::GateView::Direction::Clockwise;
        m_gate.rotateToGlyph(m_address[m_index], direction);
        m_step = Step::Rotating;
        break;
    }

    case Step::Rotating:
        if (m_gate.isRotating())
            break;
        if (last && !m_destination) {
            // No gate at the other end: the master chevron engages but cannot lock.
            m_gate.engageMaster();
            m_timer = FailureDelay;
            setState(State::Failing);
            break;
        }
        m_gate.engageChevron(gate::GateView::chevronSlot(static_cast<int>(m_index), length));
        m_step = Step::Engaging;
        break;

    case Step::Engaging:
        if (m_gate.isEngaging())
            break;
        ++m_locked;
        message("Chevron " + std::to_string(m_locked) + " verrouillé : "
                + std::string(gate::glyphName(m_address[m_index])));
        m_timer = PauseBetweenChevrons;
        m_step = Step::Pause;
        break;

    case Step::Pause:
        m_timer -= dt;
        if (m_timer > 0.f)
            break;
        if (last) {
            m_gate.horizon().open();
            setState(State::Opening);
        } else {
            ++m_index;
            m_step = Step::Rotate;
        }
        break;
    }
}

} // namespace sgc::control
