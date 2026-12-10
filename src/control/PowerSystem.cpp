#include "control/PowerSystem.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace sgc::control {

namespace {
constexpr float GeneratorStartTime = 8.f;
constexpr float ChargeRate = 25.f;         // power taken to recharge the capacitors
constexpr float TransformerFaultCap = 45.f;
constexpr float SheddingNotice = 30.f;
constexpr float LowCharge = 0.25f;
} // namespace

PowerSystem::PowerSystem()
{
    setIncidentDelay(m_delayLow, m_delayHigh);
}

float PowerSystem::randomBetween(float low, float high)
{
    return std::uniform_real_distribution<float>(low, high)(m_random);
}

void PowerSystem::message(const std::string& text, Severity severity)
{
    if (m_onMessage)
        m_onMessage(text, severity);
}

void PowerSystem::setIncidentDelay(float low, float high)
{
    m_delayLow = low;
    m_delayHigh = high;
    m_nextIncident = std::isfinite(low) ? randomBetween(low, high) : std::numeric_limits<float>::infinity();
}

float PowerSystem::grid() const
{
    float power = GridCapacity;
    switch (m_incident) {
    case Incident::None:
    case Incident::SheddingNotice:
        break;
    case Incident::Brownout:
    case Incident::Shedding:
        power = m_gridLevel;
        break;
    case Incident::Overload:
    case Incident::Blackout:
        return 0.f;
    }
    return m_transformerFault ? std::min(power, TransformerFaultCap) : power;
}

bool PowerSystem::canSupply(float power, float seconds) const
{
    return std::max(0.f, power - available()) * seconds <= m_charge;
}

bool PowerSystem::triggerIncident()
{
    if (m_incident != Incident::None)
        return false;
    const float roll = randomBetween(0.f, 1.f);
    start(roll < 0.40f   ? Incident::Brownout
          : roll < 0.65f ? Incident::SheddingNotice
          : roll < 0.85f ? Incident::Overload
                         : Incident::Blackout);
    return true;
}

void PowerSystem::start(Incident incident)
{
    m_incident = incident;
    switch (incident) {
    case Incident::None:
        break;
    case Incident::Brownout:
        m_gridLevel = randomBetween(40.f, 70.f);
        m_incidentTime = randomBetween(60.f, 180.f);
        message("Baisse de tension du réseau électrique", Severity::Warning);
        break;
    case Incident::SheddingNotice:
        m_incidentTime = SheddingNotice;
        message("Délestage du réseau civil dans 30 secondes", Severity::Warning);
        break;
    case Incident::Shedding:
        m_gridLevel = 35.f;
        m_incidentTime = randomBetween(180.f, 360.f);
        message("Délestage en cours : puissance du réseau réduite", Severity::Warning);
        break;
    case Incident::Overload:
        m_incidentTime = std::numeric_limits<float>::infinity(); // until the breaker is reset
        message("Surcharge : le disjoncteur principal a sauté !", Severity::Error);
        break;
    case Incident::Blackout:
        m_incidentTime = randomBetween(90.f, 300.f);
        message("Panne totale du réseau électrique !", Severity::Error);
        break;
    }
}

void PowerSystem::end()
{
    m_incident = Incident::None;
    setIncidentDelay(m_delayLow, m_delayHigh);
    message("Réseau électrique rétabli", Severity::Success);
}

void PowerSystem::toggleGenerator()
{
    if (m_generator == Generator::Off) {
        m_generator = Generator::Starting;
        m_generatorTime = GeneratorStartTime;
        message("Démarrage du générateur au naquadah", Severity::Info);
    } else {
        m_generator = Generator::Off;
        message("Générateur au naquadah arrêté", Severity::Info);
    }
}

void PowerSystem::resetBreaker()
{
    if (m_incident == Incident::Overload)
        end();
}

void PowerSystem::update(float dt, float timeScale, float demand)
{
    if (m_incident == Incident::None) {
        m_nextIncident -= dt * timeScale;
        if (m_nextIncident <= 0.f)
            triggerIncident();
    } else {
        m_incidentTime -= dt * timeScale;
        if (m_incidentTime <= 0.f) {
            if (m_incident == Incident::SheddingNotice)
                start(Incident::Shedding);
            else
                end();
        }
    }

    if (m_generator == Generator::Starting) {
        m_generatorTime -= dt;
        if (m_generatorTime <= 0.f) {
            m_generator = Generator::On;
            message("Générateur au naquadah en ligne", Severity::Success);
        }
    }

    // The capacitors fill the gap, or recharge on what is left.
    m_demand = demand;
    const float supply = available();
    if (supply >= demand) {
        m_delivered = demand;
        m_charge = std::min(CapacitorCapacity, m_charge + std::min(ChargeRate, supply - demand) * dt);
    } else {
        const float drawn = std::min((demand - supply) * dt, m_charge);
        m_charge -= drawn;
        m_delivered = supply + (dt > 0.f ? drawn / dt : 0.f);
    }
    m_ratio = demand > 0.f ? std::min(1.f, m_delivered / demand) : 1.f;

    if (!m_chargeLow && charge() < LowCharge) {
        m_chargeLow = true;
        message("Condensateurs presque vides", Severity::Warning);
    } else if (m_chargeLow && charge() > 2.f * LowCharge) {
        m_chargeLow = false;
    }
}

std::string PowerSystem::describe() const
{
    switch (m_incident) {
    case Incident::None:
        return "RÉSEAU NOMINAL";
    case Incident::Brownout:
        return "BAISSE DE TENSION";
    case Incident::SheddingNotice:
        return "DÉLESTAGE IMMINENT";
    case Incident::Shedding:
        return "DÉLESTAGE EN COURS";
    case Incident::Overload:
        return "DISJONCTEUR OUVERT";
    case Incident::Blackout:
        return "PANNE TOTALE DU RÉSEAU";
    }
    return {};
}

} // namespace sgc::control
