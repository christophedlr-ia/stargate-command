#include "control/GateSystems.hpp"

#include <algorithm>

namespace sgc::control {

namespace {
constexpr int ChevronCount = 9;
} // namespace

std::optional<std::size_t> GateSystems::find(System system, int slot) const
{
    for (std::size_t i = 0; i < m_faults.size(); ++i)
        if (m_faults[i].system == system && (system != System::Chevron || m_faults[i].slot == slot))
            return i;
    return std::nullopt;
}

void GateSystems::inject(System system, int slot)
{
    if (system != System::Chevron)
        slot = -1;
    if (!find(system, slot))
        m_faults.push_back({system, slot, false});
}

bool GateSystems::injectRandom(std::mt19937& random)
{
    std::vector<Fault> candidates;
    for (const System system : {System::Power, System::Rotation, System::Iris, System::Sensors})
        if (!find(system, -1))
            candidates.push_back({system});
    for (int slot = 0; slot < ChevronCount; ++slot)
        if (!find(System::Chevron, slot))
            candidates.push_back({System::Chevron, slot});
    if (candidates.empty())
        return false;
    const auto& pick = candidates[std::uniform_int_distribution<std::size_t>(0, candidates.size() - 1)(random)];
    inject(pick.system, pick.slot);
    return true;
}

bool GateSystems::hasFault(System system) const
{
    return std::ranges::any_of(m_faults, [system](const Fault& f) { return f.system == system; });
}

bool GateSystems::chevronFaulty(int slot) const
{
    return find(System::Chevron, slot).has_value();
}

std::size_t GateSystems::detectedCount() const
{
    return static_cast<std::size_t>(std::ranges::count_if(m_faults, &Fault::detected));
}

void GateSystems::detect(System system, int slot)
{
    for (auto& fault : m_faults)
        if (fault.system == system && (slot < 0 || fault.slot == slot))
            fault.detected = true;
}

bool GateSystems::repair(const Fault& fault)
{
    const auto index = find(fault.system, fault.slot);
    if (!index || !m_faults[*index].detected)
        return false;
    m_faults.erase(m_faults.begin() + static_cast<std::ptrdiff_t>(*index));
    return true;
}

std::string GateSystems::describe(const Fault& fault)
{
    switch (fault.system) {
    case System::Power:
        return "Alimentation : transformateur principal instable";
    case System::Rotation:
        return "Anneau : moteur de rotation grippé";
    case System::Chevron:
        return fault.slot == 0 ? "Chevron maître : verrou défectueux"
                               : "Chevron en position " + std::to_string(fault.slot + 1) + " : verrou défectueux";
    case System::Iris:
        return "Iris : vérins hydrauliques bloqués";
    case System::Sensors:
        return "Capteurs : récepteur de codes d'identification hors service";
    }
    return {};
}

} // namespace sgc::control
