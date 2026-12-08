#include "core/Resources.hpp"

#include <array>
#include <stdexcept>
#include <system_error>

namespace sgc {

namespace {
constexpr const char* FontFile = "fonts/ShareTechMono-Regular.ttf";
}

Resources::Resources(const std::filesystem::path& executablePath)
    : m_assetsDir(findAssetsDir(executablePath))
{
    const auto fontPath = m_assetsDir / FontFile;
    if (!m_font.openFromFile(fontPath))
        throw std::runtime_error("Unable to load font: " + fontPath.string());
}

std::filesystem::path Resources::findAssetsDir(const std::filesystem::path& executablePath)
{
    std::error_code ec;
    const std::array<std::filesystem::path, 3> candidates{
        executablePath.parent_path() / "assets",
        std::filesystem::current_path(ec) / "assets",
        std::filesystem::path(SGC_SOURCE_ASSETS_DIR),
    };

    for (const auto& dir : candidates) {
        if (std::filesystem::exists(dir / FontFile, ec))
            return dir;
    }
    throw std::runtime_error("Assets directory not found");
}

} // namespace sgc
