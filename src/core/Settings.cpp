#include "core/Settings.hpp"

#include "core/Paths.hpp"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>

namespace sgc {

namespace {
std::string trim(const std::string& text)
{
    const auto first = text.find_first_not_of(" \t\r");
    if (first == std::string::npos)
        return {};
    const auto last = text.find_last_not_of(" \t\r");
    return text.substr(first, last - first + 1);
}

template <typename T>
bool parse(const std::string& text, T& value)
{
    std::istringstream in(text);
    T parsed{};
    if (!(in >> parsed))
        return false;
    value = parsed;
    return true;
}
} // namespace

std::filesystem::path Settings::defaultPath()
{
    return dataDirectory() / "settings.txt";
}

bool Settings::load(const std::filesystem::path& path)
{
    std::ifstream in(path);
    if (!in)
        return false;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line.front() == '#')
            continue;
        const auto equal = line.find('=');
        if (equal == std::string::npos)
            continue;
        const std::string key = trim(line.substr(0, equal));
        const std::string value = trim(line.substr(equal + 1));
        int number = 0;
        if (key == "width")
            parse(value, width);
        else if (key == "height")
            parse(value, height);
        else if (key == "fullscreen" && parse(value, number))
            fullscreen = number != 0;
        else if (key == "volume" && parse(value, number))
            volume = std::clamp(number, 0, 100);
        else if (key == "muted" && parse(value, number))
            muted = number != 0;
        else if (key == "time_scale" && parse(value, timeScale))
            timeScale = std::clamp(timeScale, 1.f, 600.f);
        else if (key == "arrivals" && parse(value, number))
            arrivals = static_cast<Arrivals>(std::clamp(number, 0, 3));
        else if (key == "random_faults" && parse(value, number))
            randomFaults = number != 0;
        else if (key == "power_incidents" && parse(value, number))
            powerIncidents = static_cast<Arrivals>(std::clamp(number, 0, 3));
    }
    width = std::clamp(width, 800u, 7680u);
    height = std::clamp(height, 450u, 4320u);
    return true;
}

bool Settings::save(const std::filesystem::path& path) const
{
    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);
    std::ofstream out(path, std::ios::trunc);
    if (!out)
        return false;
    out << "# stargate-command settings\n"
        << "width = " << width << '\n'
        << "height = " << height << '\n'
        << "fullscreen = " << (fullscreen ? 1 : 0) << '\n'
        << "volume = " << volume << '\n'
        << "muted = " << (muted ? 1 : 0) << '\n'
        << "time_scale = " << timeScale << '\n'
        << "arrivals = " << static_cast<int>(arrivals) << '\n'
        << "random_faults = " << (randomFaults ? 1 : 0) << '\n'
        << "power_incidents = " << static_cast<int>(powerIncidents) << '\n';
    return static_cast<bool>(out);
}

} // namespace sgc
