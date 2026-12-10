#pragma once

#include "control/GateSystems.hpp"
#include "control/PowerSystem.hpp"
#include "dial/Address.hpp"
#include "dial/GateNetwork.hpp"
#include "gate/GateView.hpp"

#include <cstddef>
#include <functional>
#include <optional>
#include <random>
#include <string>

namespace sgc::control {

/// State machine of the gate. Every transition goes through setState() and is
/// notified. Outgoing dialing turns the ring and locks the chevrons; the last
/// symbol opens the vortex if a gate answers, otherwise the final chevron will
/// not lock.
class GateController {
public:
    enum class State { Idle, Dialing, Failing, Opening, Connected, Closing, Maintenance };
    enum class Direction { Outgoing, Incoming };
    enum class Severity { Info, Success, Warning, Error };

    /// A wormhole cannot be maintained longer than 38 minutes.
    static constexpr float MaxConnectionTime = 38.f * 60.f;

    /// Identification code sent by travellers through an incoming wormhole.
    struct IdCode {
        std::string code;
        std::string sender; // empty for an unknown code
    };

    GateController(gate::GateView& gate, GateSystems& systems, PowerSystem& power);

    [[nodiscard]] const PowerSystem& power() const { return m_power; }
    /// Power the gate asks for in its current state.
    [[nodiscard]] float powerDemand() const;
    /// How close an underpowered outgoing wormhole is to collapsing, 0 to 1.
    [[nodiscard]] float starvation() const;

    /// Reserves the idle gate for a diagnostic or a repair. Returns false if busy.
    bool beginMaintenance();
    void endMaintenance();

    /// Unscheduled activation from another gate. Returns false if busy.
    bool incoming();

    /// Starts dialing out. Returns false (and reports why) if the gate is busy
    /// or the address is invalid.
    bool dial(const dial::Address& address);
    /// Interrupts dialing, or shuts down an outgoing wormhole.
    void abort();

    void update(float dt);

    [[nodiscard]] State state() const { return m_state; }
    [[nodiscard]] Direction direction() const { return m_direction; }
    [[nodiscard]] bool isIdle() const { return m_state == State::Idle; }
    [[nodiscard]] const dial::Address& address() const { return m_address; }
    [[nodiscard]] std::size_t lockedCount() const { return m_locked; }
    /// Destination of the current outgoing connection, or nullptr.
    [[nodiscard]] const dial::Destination* destination() const { return m_destination ? &*m_destination : nullptr; }

    /// Code received during an incoming connection, if any yet.
    [[nodiscard]] const std::optional<IdCode>& receivedCode() const { return m_code; }

    /// Seconds left before the wormhole closes by itself (while connected).
    [[nodiscard]] float remainingTime() const { return m_remaining; }

    /// Speeds up simulated durations (connection limit, arrivals), not animations.
    void setTimeScale(float scale) { m_timeScale = scale > 0.f ? scale : 1.f; }
    [[nodiscard]] float timeScale() const { return m_timeScale; }

    /// French name of a state (UTF-8), for display.
    [[nodiscard]] static std::string describe(State state, Direction direction);

    /// Finds the gate answering at an address (the gate registry by default).
    void setResolver(std::function<const dial::Destination*(const dial::Address&)> resolver)
    {
        m_resolver = std::move(resolver);
    }
    void setOnMessage(std::function<void(const std::string&, Severity)> callback) { m_onMessage = std::move(callback); }
    /// Travellers or debris hit the closed iris.
    void setOnImpact(std::function<void()> callback) { m_onImpact = std::move(callback); }
    void setOnStateChanged(std::function<void(State, Direction)> callback) { m_onStateChanged = std::move(callback); }

private:
    enum class Step { Rotate, Rotating, Engaging, Pause };

    void setState(State state);
    void message(const std::string& text, Severity severity = Severity::Info);
    void updatePower(float dt);
    [[nodiscard]] float addressFactor() const;
    void updateDialing(float dt);
    void updateIncoming(float dt);
    void finish(const std::string& text, Severity severity);

    gate::GateView& m_gate;
    GateSystems& m_systems;
    PowerSystem& m_power;
    float m_starved = 0.f; // seconds of missing power, weighted by the gap
    bool m_unstable = false; // the lack of power was reported
    std::string m_failure; // reason shown when the dialing fails
    State m_state = State::Idle;
    Direction m_direction = Direction::Outgoing;
    Step m_step = Step::Rotate;
    dial::Address m_address;
    std::optional<dial::Destination> m_destination; // copied: the address book may change meanwhile
    std::size_t m_index = 0;  // symbol being encoded
    std::size_t m_locked = 0; // symbols locked so far
    float m_timer = 0.f;
    float m_remaining = 0.f;
    float m_timeScale = 1.f;
    float m_elapsed = 0.f; // time since an incoming wormhole opened
    int m_incomingStage = 0;
    std::optional<IdCode> m_code;
    std::mt19937 m_random{std::random_device{}()};

    std::function<const dial::Destination*(const dial::Address&)> m_resolver = dial::findDestination;
    std::function<void(const std::string&, Severity)> m_onMessage;
    std::function<void(State, Direction)> m_onStateChanged;
    std::function<void()> m_onImpact;
};

} // namespace sgc::control
