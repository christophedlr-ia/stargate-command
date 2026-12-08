#include "core/EventLog.hpp"

#include <ctime>
#include <fstream>
#include <system_error>

namespace sgc {

void EventLog::add(Level level, std::string source, std::string text)
{
    m_entries.push_back({std::chrono::system_clock::now(), level, std::move(source), std::move(text)});
    if (m_entries.size() > MaxEntries)
        m_entries.pop_front();
    ++m_revision;
}

std::string EventLog::formatTime(std::chrono::system_clock::time_point time, bool withDate)
{
    const std::time_t seconds = std::chrono::system_clock::to_time_t(time);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &seconds);
#else
    localtime_r(&seconds, &local);
#endif
    char buffer[32];
    std::strftime(buffer, sizeof buffer, withDate ? "%Y-%m-%d %H:%M:%S" : "%H:%M:%S", &local);
    return buffer;
}

const char* EventLog::levelName(Level level)
{
    switch (level) {
    case Level::Info:
        return "INFO";
    case Level::Success:
        return "SUCCÈS";
    case Level::Warning:
        return "ALERTE";
    case Level::Error:
        return "ERREUR";
    }
    return "";
}

bool EventLog::exportTo(const std::filesystem::path& path, const std::vector<const Entry*>& entries)
{
    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);
    std::ofstream out(path, std::ios::trunc);
    if (!out)
        return false;
    out << "# Stargate Command - journal des événements (" << formatTime(std::chrono::system_clock::now(), true)
        << ")\n";
    for (const Entry* entry : entries)
        out << formatTime(entry->time, true) << '\t' << levelName(entry->level) << '\t' << entry->source << '\t'
            << entry->text << '\n';
    return static_cast<bool>(out);
}

} // namespace sgc
