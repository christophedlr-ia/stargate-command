#pragma once

#include <array>
#include <optional>
#include <random>
#include <string>
#include <vector>

namespace sgc::control {

/// Health of the gate's subsystems. Faults stay hidden until a diagnostic
/// detects them; only detected faults can be repaired.
class GateSystems {
public:
    enum class System { Power, Rotation, Chevron, Iris, Sensors };

    struct Fault {
        System system;
        int slot = -1; // chevron slot (0 = master) for System::Chevron
        bool detected = false;
    };

    /// Adds a random fault on a healthy part. Returns false if everything has
    /// already failed.
    bool injectRandom(std::mt19937& random);
    void inject(System system, int slot = -1);

    [[nodiscard]] bool hasFault(System system) const;
    [[nodiscard]] bool chevronFaulty(int slot) const;
    [[nodiscard]] const std::vector<Fault>& faults() const { return m_faults; }
    [[nodiscard]] std::size_t detectedCount() const;

    /// Marks faults of a system (or of one chevron) as detected.
    void detect(System system, int slot = -1);
    /// Removes a detected fault. Returns false if it was not detected.
    bool repair(const Fault& fault);

    /// French description of a fault (UTF-8).
    [[nodiscard]] static std::string describe(const Fault& fault);

private:
    [[nodiscard]] std::optional<std::size_t> find(System system, int slot) const;

    std::vector<Fault> m_faults;
};

} // namespace sgc::control
