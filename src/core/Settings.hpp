#pragma once

#include <filesystem>

namespace sgc {

/// User preferences, saved as "key = value" lines in the data directory.
struct Settings {
    enum class Arrivals { Never, Rare, Normal, Frequent };

    unsigned width = 1600;
    unsigned height = 900;
    bool fullscreen = false;
    int volume = 70; // 0 to 100
    bool muted = false;
    float timeScale = 1.f; // speeds up simulated durations
    Arrivals arrivals = Arrivals::Normal;
    bool randomFaults = true;
    Arrivals powerIncidents = Arrivals::Normal; // same frequency scale

    [[nodiscard]] static std::filesystem::path defaultPath();

    /// Unknown keys and invalid values are ignored. Returns false if the file
    /// cannot be read (the current values are kept).
    bool load(const std::filesystem::path& path);
    bool save(const std::filesystem::path& path) const;
};

} // namespace sgc
