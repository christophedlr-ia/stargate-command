#include "control/GateController.hpp"

#include "gate/Glyphs.hpp"

#include <algorithm>

namespace sgc::control {

using namespace dial;

namespace {
constexpr float PauseBetweenChevrons = 0.35f;
constexpr float RingSettleDelay = 1.2f; // the ring's stop is heard before the chevron engages
constexpr float IncomingChevronPause = 0.25f;
// Incoming wormhole timeline, in seconds after it opened.
constexpr float CodeTime = 4.f;
constexpr float ArrivalTime = 12.f;
constexpr float RemoteCloseTime = 18.f;
constexpr float FailureDelay = 0.8f; // pause before the chevrons release after a failure
constexpr float OpeningPower = 100.f;
constexpr float OpeningReserve = 6.f;      // seconds the opening power must be available
constexpr float DialingStarvationTime = 2.f; // dialing without half its power
constexpr float CollapseTime = 5.f;          // outgoing wormhole without any power
} // namespace

GateController::GateController(gate::GateView& gate, GateSystems& systems, PowerSystem& power)
    : m_gate(gate)
    , m_systems(systems)
    , m_power(power)
{
}

float GateController::addressFactor() const
{
    // Leaving the galaxy takes far more power.
    return m_address.size() >= 9 ? 1.5f : m_address.size() == 8 ? 1.25f : 1.f;
}

float GateController::powerDemand() const
{
    const bool remote = m_direction == Direction::Incoming; // powered by the calling gate
    const float locked = static_cast<float>(m_locked);
    float power = 2.f;
    switch (m_state) {
    case State::Idle:
        break;
    case State::Maintenance:
        power = 12.f;
        break;
    case State::Dialing:
    case State::Failing:
        power = remote ? 6.f + locked : 18.f + 6.f * locked;
        break;
    case State::Opening:
        power = remote ? 30.f : OpeningPower * addressFactor();
        break;
    case State::Connected:
        power = remote ? 12.f : 60.f * addressFactor();
        break;
    case State::Closing:
        power = 15.f;
        break;
    }
    const auto iris = m_gate.iris().state();
    if (m_power.hasMainPower() && (iris == gate::Iris::State::Closing || iris == gate::Iris::State::Opening))
        power += 4.f; // hydraulics
    return power;
}

float GateController::starvation() const
{
    return m_state == State::Connected ? std::min(1.f, m_starved / CollapseTime) : 0.f;
}

void GateController::updatePower(float dt)
{
    m_gate.iris().setPowered(m_power.hasMainPower());

    const bool outgoing = m_direction == Direction::Outgoing;
    const float ratio = m_power.ratio();
    m_gate.setRotationSpeed(m_state == State::Dialing && outgoing ? std::clamp(ratio, 0.25f, 1.f) : 1.f);

    if (!outgoing || (m_state != State::Dialing && m_state != State::Connected)) {
        m_starved = 0.f;
        m_unstable = false;
        return;
    }
    if (m_state == State::Dialing) {
        m_starved = ratio < 0.5f ? m_starved + dt : 0.f;
        if (m_starved >= DialingStarvationTime) {
            m_gate.stopRotation();
            finish("Numérotation interrompue : alimentation insuffisante", Severity::Error);
        }
        return;
    }
    m_starved = ratio < 0.99f ? m_starved + (1.f - ratio) * dt : std::max(0.f, m_starved - dt);
    if (m_starved <= 0.f)
        m_unstable = false;
    if (m_starved > 0.f && !m_unstable) {
        m_unstable = true;
        message("Vortex instable : alimentation insuffisante !", Severity::Warning);
    }
    if (m_starved >= CollapseTime) {
        m_gate.horizon().close();
        setState(State::Closing);
        message("Le vortex s'est effondré faute d'énergie", Severity::Error);
    }
}

bool GateController::beginMaintenance()
{
    if (m_state != State::Idle)
        return false;
    setState(State::Maintenance);
    return true;
}

void GateController::endMaintenance()
{
    if (m_state == State::Maintenance)
        setState(State::Idle);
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
    case State::Maintenance:
        return "MAINTENANCE";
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

    if (!m_power.canSupply(powerDemand() + 18.f, 5.f)) {
        message("Alimentation insuffisante pour numéroter", Severity::Error);
        return false;
    }

    m_address = address;
    const Destination* destination = m_resolver ? m_resolver(address) : nullptr;
    m_destination = destination ? std::optional<Destination>(*destination) : std::nullopt;
    m_index = 0;
    m_locked = 0;
    m_step = Step::Rotate;
    m_starved = 0.f;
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
    if (m_systems.hasFault(GateSystems::System::Iris)) {
        message("Activation extérieure non programmée : iris bloqué, fermeture impossible !", Severity::Error);
    } else if (!m_power.hasMainPower()) {
        if (!m_gate.iris().isClosed())
            message("Activation extérieure sans courant : fermer l'iris à la main !", Severity::Error);
        else
            message("Activation extérieure non programmée !", Severity::Warning);
    } else if (!m_gate.iris().isClosedOrClosing()) {
        m_gate.iris().close();
        message("Activation extérieure non programmée : fermeture automatique de l'iris", Severity::Warning);
    } else {
        message("Activation extérieure non programmée !", Severity::Warning);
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
    case State::Maintenance:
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
        if (m_systems.hasFault(GateSystems::System::Sensors)) {
            message("Capteurs en défaut : impossible de lire le code d'identification", Severity::Error);
        } else if (roll < 6) {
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
        if (blocked && m_onImpact)
            m_onImpact();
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
    updatePower(dt);
    switch (m_state) {
    case State::Idle:
    case State::Maintenance:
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
            finish(m_failure, Severity::Error);
        break;
    case State::Opening:
        if (m_gate.horizon().state() == gate::EventHorizon::State::Open) {
            m_remaining = MaxConnectionTime;
            m_elapsed = 0.f;
            setState(State::Connected);
            if (m_direction == Direction::Incoming)
                message("Vortex entrant établi : en attente du code d'identification", Severity::Warning);
            else
                message("Vortex établi avec " + m_destination->displayName(), Severity::Success);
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
            m_timer = 0.f;
            m_step = Step::Rotating;
            break;
        }
        if (m_systems.hasFault(GateSystems::System::Rotation)) {
            finish("Anneau bloqué : la porte ne peut pas tourner", Severity::Error);
            break;
        }
        // The ring changes direction for each symbol.
        const auto direction = m_index % 2 == 0 ? gate::GateView::Direction::CounterClockwise
                                                : gate::GateView::Direction::Clockwise;
        m_gate.rotateToGlyph(m_address[m_index], direction);
        m_timer = RingSettleDelay;
        m_step = Step::Rotating;
        break;
    }

    case Step::Rotating: {
        if (m_gate.isRotating())
            break;
        // Short pause once the ring has stopped.
        m_timer -= dt;
        if (m_timer > 0.f)
            break;
        const int slot = gate::GateView::chevronSlot(static_cast<int>(m_index), length);
        const std::string chevron = "Chevron " + std::to_string(m_index + 1) + " non verrouillé : ";
        m_failure.clear();
        if (m_systems.chevronFaulty(slot))
            m_failure = chevron + "verrou défectueux";
        else if (last && !m_destination)
            m_failure = chevron + "aucune porte ne répond à cette adresse";
        else if (last && m_direction == Direction::Outgoing
                 && (m_systems.hasFault(GateSystems::System::Power)
                     || !m_power.canSupply(OpeningPower * addressFactor(), OpeningReserve)))
            m_failure = chevron + "puissance insuffisante pour établir le vortex";
        if (!m_failure.empty()) {
            // The chevron engages but cannot lock.
            if (slot == 0)
                m_gate.engageMaster();
            m_timer = FailureDelay;
            setState(State::Failing);
            break;
        }
        m_gate.engageChevron(slot);
        m_step = Step::Engaging;
        break;
    }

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
