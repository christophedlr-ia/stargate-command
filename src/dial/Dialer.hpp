#pragma once

#include "dial/Address.hpp"
#include "dial/GateNetwork.hpp"
#include "gate/GateView.hpp"

#include <cstddef>
#include <functional>
#include <optional>
#include <string>

namespace sgc::dial {

/// Drives the gate through a dialing sequence: for each symbol the ring turns
/// to the glyph and the chevron locks; the last symbol opens the vortex if a
/// gate answers at that address, otherwise the final chevron will not lock.
class Dialer {
public:
    enum class State { Idle, Dialing, Failing, Connecting, Connected, Closing };
    enum class Severity { Info, Success, Warning, Error };

    explicit Dialer(gate::GateView& gate);

    /// Starts dialing. Returns false (and reports why) if the gate is busy or
    /// the address is invalid.
    bool dial(const Address& address);
    /// Interrupts dialing, or shuts down an established wormhole.
    void abort();

    void update(float dt);

    [[nodiscard]] State state() const { return m_state; }
    [[nodiscard]] bool isIdle() const { return m_state == State::Idle; }
    [[nodiscard]] const Address& address() const { return m_address; }
    [[nodiscard]] std::size_t lockedCount() const { return m_locked; }
    /// Destination of the current connection, or nullptr.
    [[nodiscard]] const Destination* destination() const { return m_destination ? &*m_destination : nullptr; }

    /// Finds the gate answering at an address (the gate network by default).
    void setResolver(std::function<const Destination*(const Address&)> resolver) { m_resolver = std::move(resolver); }

    void setOnMessage(std::function<void(const std::string&, Severity)> callback)
    {
        m_onMessage = std::move(callback);
    }

private:
    enum class Step { Rotate, Rotating, Engaging, Pause };

    void message(const std::string& text, Severity severity = Severity::Info);
    void updateDialing(float dt);
    void finish(const std::string& text, Severity severity);

    gate::GateView& m_gate;
    State m_state = State::Idle;
    Step m_step = Step::Rotate;
    Address m_address;
    std::optional<Destination> m_destination; // copied: the address book may change meanwhile
    std::function<const Destination*(const Address&)> m_resolver = findDestination;
    std::size_t m_index = 0;  // symbol being encoded
    std::size_t m_locked = 0; // symbols locked so far
    float m_timer = 0.f;
    std::function<void(const std::string&, Severity)> m_onMessage;
};

} // namespace sgc::dial
