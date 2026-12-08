#pragma once

#include <SFML/Graphics/Font.hpp>

#include <filesystem>

namespace sgc {

/// Locates the assets directory and owns shared resources (fonts).
/// Only fonts are loaded from disk: every visual is generated in code.
class Resources {
public:
    /// Throws std::runtime_error if the assets cannot be found or loaded.
    explicit Resources(const std::filesystem::path& executablePath);

    [[nodiscard]] const sf::Font& font() const { return m_font; }
    [[nodiscard]] const std::filesystem::path& assetsDir() const { return m_assetsDir; }

private:
    static std::filesystem::path findAssetsDir(const std::filesystem::path& executablePath);

    std::filesystem::path m_assetsDir;
    sf::Font m_font;
};

} // namespace sgc
