#include "core/Paths.hpp"

#include <cstdlib>

namespace sgc {

std::filesystem::path dataDirectory()
{
    std::filesystem::path base;
#ifdef _WIN32
    if (const char* appData = std::getenv("APPDATA"))
        base = appData;
#else
    if (const char* xdg = std::getenv("XDG_DATA_HOME"); xdg && *xdg)
        base = xdg;
    else if (const char* home = std::getenv("HOME"))
        base = std::filesystem::path(home) / ".local" / "share";
#endif
    if (base.empty())
        base = ".";
    return base / "stargate-command";
}

} // namespace sgc
