#include "control/GateController.hpp"

#include "gate/Glyphs.hpp"

namespace sgc::control {

using namespace dial;

namespace {
constexpr float PauseBetweenChevrons = 0.35f;
constexpr float IncomingChevronPause = 0.25f;
// Incoming wormhole timeline, in seconds after it opened.
constexpr float CodeTime = 4.f;
constexpr float ArrivalTime = 12.f;
constexpr float RemoteCloseTime = 18.f;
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

bool GateController::incoming()
{
    if (m_state != State::Idle)
        return false;
    // The calling gate is one of the registry; its address is never revealed.
    const auto& gates = destinations();
    std::uniform_int_distribution<std::size_t> pick(0, gates.size() - 1);
    m_destination = gates[pick(m_random)];
    m_address = m_destination->address;
    m_index = 0;
    m_locked = 0;
    m_step = Step::Rotate;
    m_code.reset();
    m_incomingStage = 0;
    m_direction = Direction::Incoming;
    m_gate.resetChevrons();
    setState(State::Dialing);
    message("Activation extérieure non programmée !", Severity::Warning);
    if (!m_gate.iris().isClosedOrClosing()) {
        m_gate.iris().close();
        message("Activation extérieure non programmée : fermeture automatique de l'iris", Severity::Warning);
    }
    return true;
}

void GateController::abort()
{
    if (m_direction == Direction::Incoming && m_state != State::Idle && m_state != State::Closing) {
        message("Impossible d'interrompre une activation entrante", Severity::Warning);
        return;
    }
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

void GateController::updateIncoming(float dt)
{
    m_elapsed += dt;
    if (m_incomingStage == 0 && m_elapsed >= CodeTime) {
        m_incomingStage = 1;
        // Known codes of SGC teams and allies; sometimes an unknown one, or none.
        static const IdCode Known[] = {{"2-7-0-4", "SG-1"}, {"5-1-9-3", "SG-3"}, {"8-6-2-5", "SG-7"},
                                       {"3-4-0-8", "Tok'ra"}};
        const int roll = std::uniform_int_distribution<int>(0, 9)(m_random);
        if (roll < 6) {
            m_code = Known[static_cast<std::size_t>(roll) % std::size(Known)];
            message("Code d'identification reçu : " + m_code->code + " (" + m_code->sender + ")", Severity::Success);
        } else if (roll < 8) {
            m_code = IdCode{std::to_string(std::uniform_int_distribution<int>(1000, 9999)(m_random)), ""};
            message("Code inconnu reçu : " + m_code->code + " : garder l'iris fermé", Severity::Error);
        } else {
            message("Aucun code d'identification reçu", Severity::Warning);
        }
    } else if (m_incomingStage == 1 && m_elapsed >= ArrivalTime) {
        m_incomingStage = 2;
        const bool friendly = m_code && !m_code->sender.empty();
        const bool blocked = m_gate.iris().isClosed();
        if (friendly && !blocked)
            message(m_code->sender + " est rentrée à la base", Severity::Success);
        else if (friendly)
            message("Impacts sur l'iris : " + m_code->sender + " n'a pas pu passer !", Severity::Error);
        else if (blocked)
            message("Impacts sur l'iris : intrusion repoussée", Severity::Success);
        else
            message("Intrusion : voyageurs non identifiés en salle d'embarquement !", Severity::Error);
    } else if (m_incomingStage == 2 && m_elapsed >= RemoteCloseTime) {
        m_incomingStage = 3;
        m_gate.horizon().close();
        setState(State::Closing);
        message("La porte distante a coupé le vortex");
    }
}

void GateController::finish(const std::string& text, Severity severity)
{
    m_gate.resetChevrons();
    m_locked = 0;
    m_destination.reset();
    m_code.reset();
    setState(State::Idle);
    m_direction = Direction::Outgoing;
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
            m_elapsed = 0.f;
            setState(State::Connected);
            if (m_direction == Direction::Incoming)
                message("Vortex entrant établi : en attente du code d'identification", Severity::Warning);
            else
                message("Vortex établi avec " + m_destination->name, Severity::Success);
        }
        break;
    case State::Connected:
        if (m_direction == Direction::Incoming)
            updateIncoming(dt);
        if (m_state != State::Connected)
            break;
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
        if (m_direction == Direction::Incoming) {
            // The ring does not turn for an incoming activation.
            m_step = Step::Rotating;
            break;
        }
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
        if (m_direction == Direction::Incoming) {
            message("Chevron " + std::to_string(m_locked) + " verrouillé (activation entrante)", Severity::Warning);
            m_timer = IncomingChevronPause;
        } else {
            message("Chevron " + std::to_string(m_locked) + " verrouillé : "
                    + std::string(gate::glyphName(m_address[m_index])));
            m_timer = PauseBetweenChevrons;
        }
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
