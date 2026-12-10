#pragma once

#include <functional>
#include <random>
#include <string>

namespace sgc::control {

/// Electrical supply of the gate: the civil power grid behind a breaker, a
/// backup naquadah generator, and capacitors that fill any gap for a while.
/// Powers are percentages of what opening a 7 symbol wormhole takes.
class PowerSystem {
public:
    enum class Incident { None, Brownout, SheddingNotice, Shedding, Overload, Blackout };
    enum class Generator { Off, Starting, On };
    // Same order as the status bar and event log levels.
    enum class Severity { Info, Success, Warning, Error };

    static constexpr float GridCapacity = 150.f;
    static constexpr float GeneratorCapacity = 65.f; // holds a 7 symbol wormhole, cannot open one alone
    static constexpr float CapacitorCapacity = 1500.f; // power x seconds
    static constexpr float MinimumPower = 10.f; // below, motors (iris) do not run

    PowerSystem();

    /// `demand` is the power asked for; `timeScale` speeds up the incidents.
    void update(float dt, float timeScale, float demand);

    /// Delay between random incidents, in seconds (infinite: never).
    void setIncidentDelay(float low, float high);
    /// Starts a random incident now. Returns false if one is in progress.
    bool triggerIncident();
    /// A failing transformer limits what the grid delivers.
    void setTransformerFault(bool fault) { m_transformerFault = fault; }

    void toggleGenerator();
    /// Closes the breaker tripped by an overload.
    void resetBreaker();

    [[nodiscard]] Incident incident() const { return m_incident; }
    [[nodiscard]] Generator generator() const { return m_generator; }
    [[nodiscard]] float grid() const;
    [[nodiscard]] float generatorPower() const { return m_generator == Generator::On ? GeneratorCapacity : 0.f; }
    /// Grid and generator, without the capacitors.
    [[nodiscard]] float available() const { return grid() + generatorPower(); }
    [[nodiscard]] bool hasMainPower() const { return available() >= MinimumPower; }
    /// Charge of the capacitors, 0 to 1.
    [[nodiscard]] float charge() const { return m_charge / CapacitorCapacity; }
    [[nodiscard]] float demand() const { return m_demand; }
    [[nodiscard]] float delivered() const { return m_delivered; }
    /// Part of the demand that is met, 0 to 1.
    [[nodiscard]] float ratio() const { return m_ratio; }
    /// Whether `power` can be supplied for `seconds`, capacitors included.
    [[nodiscard]] bool canSupply(float power, float seconds) const;

    /// French description of the supply (UTF-8), for display.
    [[nodiscard]] std::string describe() const;

    void setOnMessage(std::function<void(const std::string&, Severity)> callback) { m_onMessage = std::move(callback); }

private:
    void start(Incident incident);
    void end();
    void message(const std::string& text, Severity severity);
    [[nodiscard]] float randomBetween(float low, float high);

    Incident m_incident = Incident::None;
    Generator m_generator = Generator::Off;
    bool m_transformerFault = false;
    float m_gridLevel = GridCapacity; // during a brownout or a shedding
    float m_incidentTime = 0.f;       // seconds before the incident changes
    float m_generatorTime = 0.f;
    float m_charge = CapacitorCapacity;
    float m_demand = 0.f;
    float m_delivered = 0.f;
    float m_ratio = 1.f;
    bool m_chargeLow = false; // warned about the capacitors
    float m_delayLow = 1200.f;
    float m_delayHigh = 2400.f;
    float m_nextIncident = 0.f;
    std::mt19937 m_random{std::random_device{}()};
    std::function<void(const std::string&, Severity)> m_onMessage;
};

} // namespace sgc::control
