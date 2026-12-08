#pragma once

#include "core/Resources.hpp"
#include "core/SceneStack.hpp"

#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/View.hpp>

#include <filesystem>

namespace sgc {

/// Owns the window, the shared resources and the scene stack, and runs the
/// main loop. Everything is drawn in a fixed logical resolution which is
/// letterboxed to fit the window.
class Application {
public:
    static constexpr sf::Vector2f LogicalSize{1600.f, 900.f};

    explicit Application(const std::filesystem::path& executablePath);

    int run();
    void quit() { m_running = false; }

    [[nodiscard]] SceneStack& scenes() { return m_scenes; }
    [[nodiscard]] const Resources& resources() const { return m_resources; }
    [[nodiscard]] sf::RenderWindow& window() { return m_window; }

private:
    void processEvents();
    void updateView();
    [[nodiscard]] sf::Event toLogical(const sf::Event& event) const;
    [[nodiscard]] sf::Vector2i toLogical(sf::Vector2i pixel) const;

    Resources m_resources;
    sf::RenderWindow m_window;
    sf::View m_view;
    SceneStack m_scenes;
    bool m_running = true;
};

} // namespace sgc
