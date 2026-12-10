#include "control/Diagnostic.hpp"

#include <algorithm>

namespace sgc::control {

namespace {
using Severity = GateController::Severity;
using System = GateSystems::System;

constexpr float PowerTestTime = 2.5f;
constexpr float SensorTestTime = 2.f;
constexpr float JammedTestTime = 1.5f; // time to conclude a part does not move
constexpr float ChevronFaultPause = 0.5f;
constexpr float RepairTime = 3.f;
constexpr int ChevronCount = 9;
constexpr int RotationTestGlyphs = 13;
} // namespace

Diagnostic::Diagnostic(gate::GateView& gate, GateSystems& systems, GateController& controller)
    : m_gate(gate)
    , m_systems(systems)
    , m_controller(controller)
{
    const char* names[] = {"Alimentation (transformateur principal)", "Moteur de rotation de l'anneau",
                           "Verrous des 9 chevrons", "Iris", "Capteurs et récepteur de codes"};
    for (std::size_t i = 0; i < m_tests.size(); ++i)
        m_tests[i].name = names[i];
}

void Diagnostic::message(const std::string& text, Severity severity)
{
    if (m_onMessage)
        m_onMessage(text, severity);
}

bool Diagnostic::start()
{
    if (m_mode == Mode::Idle && !m_controller.power().hasMainPower()) {
        message("Diagnostic impossible : alimentation coupée", Severity::Warning);
        return false;
    }
    if (m_mode != Mode::Idle || !m_controller.beginMaintenance()) {
        message("Diagnostic impossible : la porte doit être au repos", Severity::Warning);
        return false;
    }
    for (auto& test : m_tests) {
        test.status = Status::Pending;
        test.detail.clear();
    }
    m_report.clear();
    m_mode = Mode::Testing;
    m_gate.resetChevrons();
    beginTest(0);
    message("Diagnostic de la porte en cours...");
    return true;
}

bool Diagnostic::startRepair()
{
    if (m_mode != Mode::Idle)
        return false;
    m_repairs.clear();
    for (const auto& fault : m_systems.faults())
        if (fault.detected)
            m_repairs.push_back(fault);
    if (m_repairs.empty()) {
        message("Aucune panne détectée à réparer : lancer d'abord le diagnostic", Severity::Warning);
        return false;
    }
    if (!m_controller.beginMaintenance()) {
        message("Réparation impossible : la porte doit être au repos", Severity::Warning);
        return false;
    }
    m_mode = Mode::Repairing;
    m_current = 0;
    m_timer = RepairTime;
    message("Réparation : " + GateSystems::describe(m_repairs.front()));
    return true;
}

float Diagnostic::progress() const
{
    if (m_mode == Mode::Testing)
        return static_cast<float>(m_current) / static_cast<float>(m_tests.size());
    if (m_mode == Mode::Repairing) {
        const float part = 1.f - std::clamp(m_timer / RepairTime, 0.f, 1.f);
        return (static_cast<float>(m_current) + part) / static_cast<float>(m_repairs.size());
    }
    return m_report.empty() ? 0.f : 1.f;
}

void Diagnostic::beginTest(std::size_t index)
{
    m_current = index;
    m_phase = 0;
    m_timer = 0.f;
    m_phaseTimer = 0.f;
    m_faultySlots.clear();
    m_tests[index].status = Status::Running;
}

void Diagnostic::endTest(bool ok, const std::string& detail)
{
    auto& test = m_tests[m_current];
    test.status = ok ? Status::Ok : Status::Fault;
    test.detail = detail;
    if (!ok)
        message("Défaut : " + test.name + (detail.empty() ? "" : " (" + detail + ")"), Severity::Error);
    if (m_current + 1 < m_tests.size())
        beginTest(m_current + 1);
    else
        finishRun();
}

void Diagnostic::finishRun()
{
    m_mode = Mode::Idle;
    m_controller.endMaintenance();
    const auto faults = static_cast<std::size_t>(
        std::ranges::count_if(m_tests, [](const Test& t) { return t.status == Status::Fault; }));
    if (faults == 0) {
        m_report = "Tous les systèmes sont opérationnels";
        message("Diagnostic terminé : " + m_report, Severity::Success);
    } else {
        m_report = std::to_string(faults) + " système(s) en défaut : réparation nécessaire";
        message("Diagnostic terminé : " + m_report, Severity::Error);
    }
}

void Diagnostic::update(float dt)
{
    if (m_mode == Mode::Testing)
        updateTest(dt);
    else if (m_mode == Mode::Repairing)
        updateRepair(dt);
}

void Diagnostic::updateTest(float dt)
{
    m_timer += dt;
    switch (m_current) {
    case Power:
        if (m_timer < PowerTestTime)
            break;
        if (m_systems.hasFault(System::Power)) {
            m_systems.detect(System::Power);
            endTest(false, "puissance insuffisante pour un vortex");
        } else {
            endTest(true);
        }
        break;

    case Rotation:
        if (m_systems.hasFault(System::Rotation)) {
            if (m_timer >= JammedTestTime) {
                m_systems.detect(System::Rotation);
                endTest(false, "l'anneau ne tourne pas");
            }
        } else if (m_phase == 0) {
            m_gate.rotateBy(RotationTestGlyphs);
            m_phase = 1;
        } else if (!m_gate.isRotating()) {
            endTest(true);
        }
        break;

    case Chevrons: {
        // m_phase is the slot being tested; each one engages in turn.
        if (m_gate.isEngaging())
            break;
        m_phaseTimer -= dt;
        if (m_phaseTimer > 0.f)
            break;
        if (m_phase >= ChevronCount) {
            m_gate.resetChevrons();
            if (m_faultySlots.empty()) {
                endTest(true);
            } else {
                std::string detail = m_faultySlots.size() > 1 ? "positions " : "position ";
                for (std::size_t i = 0; i < m_faultySlots.size(); ++i) {
                    m_systems.detect(System::Chevron, m_faultySlots[i]);
                    detail += (i > 0 ? ", " : "") + std::to_string(m_faultySlots[i] + 1);
                }
                endTest(false, detail);
            }
            break;
        }
        if (m_systems.chevronFaulty(m_phase)) {
            m_faultySlots.push_back(m_phase);
            m_phaseTimer = ChevronFaultPause;
        } else {
            m_gate.engageChevron(m_phase);
            m_phaseTimer = 0.f;
        }
        ++m_phase;
        break;
    }

    case Iris: {
        auto& iris = m_gate.iris();
        if (m_systems.hasFault(System::Iris)) {
            if (m_timer >= JammedTestTime) {
                m_systems.detect(System::Iris);
                endTest(false, "l'iris ne bouge pas");
            }
            break;
        }
        // Full cycle, ending in the initial position.
        if (m_phase == 0) {
            m_irisWasClosed = iris.isClosedOrClosing();
            iris.toggle();
            m_phase = 1;
        } else if (m_phase == 1 && (iris.state() == gate::Iris::State::Open || iris.isClosed())) {
            iris.toggle();
            m_phase = 2;
        } else if (m_phase == 2 && (iris.state() == gate::Iris::State::Open || iris.isClosed())) {
            endTest(true);
        }
        break;
    }

    case Sensors:
        if (m_timer < SensorTestTime)
            break;
        if (m_systems.hasFault(System::Sensors)) {
            m_systems.detect(System::Sensors);
            endTest(false, "récepteur de codes muet");
        } else {
            endTest(true);
        }
        break;
    }
}

void Diagnostic::updateRepair(float dt)
{
    m_timer -= dt;
    if (m_timer > 0.f)
        return;

    const auto& fault = m_repairs[m_current];
    m_systems.repair(fault);
    message("Réparé : " + GateSystems::describe(fault), Severity::Success);

    // A test is fixed once none of its faults remain.
    const auto testOf = [](System system) -> std::size_t {
        switch (system) {
        case System::Power: return Power;
        case System::Rotation: return Rotation;
        case System::Chevron: return Chevrons;
        case System::Iris: return Iris;
        case System::Sensors: return Sensors;
        }
        return Power;
    };
    if (!m_systems.hasFault(fault.system)) {
        auto& test = m_tests[testOf(fault.system)];
        test.status = Status::Ok;
        test.detail = "réparé";
    }

    if (++m_current < m_repairs.size()) {
        m_timer = RepairTime;
        message("Réparation : " + GateSystems::describe(m_repairs[m_current]));
        return;
    }
    m_mode = Mode::Idle;
    m_controller.endMaintenance();
    m_report = m_systems.faults().empty() ? "Réparations terminées : tous les systèmes sont opérationnels"
                                          : "Réparations terminées : relancer le diagnostic";
    message(m_report, Severity::Success);
}

} // namespace sgc::control
