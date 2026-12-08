#pragma once

#include <chrono>
#include <cstddef>
#include <deque>
#include <filesystem>
#include <string>
#include <vector>

namespace sgc {

/// Timestamped events of every module, kept in memory (latest MaxEntries).
class EventLog {
public:
    enum class Level { Info, Success, Warning, Error };

    struct Entry {
        std::chrono::system_clock::time_point time;
        Level level;
        std::string source; // module, UTF-8 (PORTE, DIAGNOSTIC...)
        std::string text;   // UTF-8
    };

    static constexpr std::size_t MaxEntries = 1000;

    void add(Level level, std::string source, std::string text);
    [[nodiscard]] const std::deque<Entry>& entries() const { return m_entries; }
    /// Incremented on every addition, to notice changes cheaply.
    [[nodiscard]] std::size_t revision() const { return m_revision; }

    /// Local time as HH:MM:SS (or full date with `withDate`).
    [[nodiscard]] static std::string formatTime(std::chrono::system_clock::time_point time, bool withDate = false);
    [[nodiscard]] static const char* levelName(Level level);

    /// Writes the given entries as text, one per line. Returns false on failure.
    static bool exportTo(const std::filesystem::path& path, const std::vector<const Entry*>& entries);

private:
    std::deque<Entry> m_entries;
    std::size_t m_revision = 0;
};

} // namespace sgc
