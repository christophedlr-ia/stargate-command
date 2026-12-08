#pragma once

#include "control/GateController.hpp"
#include "control/GateSystems.hpp"
#include "gate/GateView.hpp"

#include <array>
#include <functional>
#include <string>
#include <vector>

namespace sgc::control {

/// Gate diagnostic program: runs the tests one after the other on the real
/// gate (the ring turns, chevrons engage, the iris moves), marks the faults it
/// finds as detected, then repairs them on request.
class Diagnostic {
public:
    enum class Mode { Idle, Testing, Repairing };
    enum class Status { Pending, Running, Ok, Fault };

    struct Test {
        std::string name;
        Status status = Status::Pending;
        std::string detail;
    };

    using MessageHandler = std::function<void(const std::string&, GateController::Severity)>;

    Diagnostic(gate::GateView& gate, GateSystems& systems, GateController& controller);

    /// Both need the gate idle; return false (and say why) otherwise.
    bool start();
    bool startRepair();

    void update(float dt);

    [[nodiscard]] Mode mode() const { return m_mode; }
    [[nodiscard]] const std::array<Test, 5>& tests() const { return m_tests; }
    /// Progress of the current run, 0 to 1.
    [[nodiscard]] float progress() const;
    /// Summary of the last run (UTF-8), empty before the first one.
    [[nodiscard]] const std::string& report() const { return m_report; }

    void setOnMessage(MessageHandler handler) { m_onMessage = std::move(handler); }

private:
    enum Index { Power, Rotation, Chevrons, Iris, Sensors };

    void message(const std::string& text, GateController::Severity severity = GateController::Severity::Info);
    void beginTest(std::size_t index);
    void endTest(bool ok, const std::string& detail = {});
    void updateTest(float dt);
    void updateRepair(float dt);
    void finishRun();

    gate::GateView& m_gate;
    GateSystems& m_systems;
    GateController& m_controller;
    std::array<Test, 5> m_tests;
    Mode m_mode = Mode::Idle;
    std::size_t m_current = 0;
    int m_phase = 0;       // step inside the current test
    float m_timer = 0.f;
    float m_phaseTimer = 0.f;
    std::vector<int> m_faultySlots;
    bool m_irisWasClosed = false;
    std::vector<GateSystems::Fault> m_repairs;
    std::string m_report;
    MessageHandler m_onMessage;
};

} // namespace sgc::control
