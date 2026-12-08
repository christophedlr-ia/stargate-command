#include "core/Application.hpp"

#include "scenes/MainScene.hpp"
#include "ui/Theme.hpp"

#include <SFML/System/Clock.hpp>

#include <algorithm>
#include <cmath>

namespace sgc {

namespace {
constexpr float MaxFrameTime = 0.1f; // avoid huge steps after a stall
}

Application::Application(const std::filesystem::path& executablePath)
    : m_resources(executablePath)
    , m_view(sf::FloatRect({0.f, 0.f}, LogicalSize))
{
    m_settings.load(Settings::defaultPath());
    applyDisplay();

    m_scenes.push(std::make_unique<MainScene>(*this));
    m_scenes.applyPending();
}

int Application::run()
{
    sf::Clock clock;
    while (m_running && m_window.isOpen()) {
        const float dt = std::min(clock.restart().asSeconds(), MaxFrameTime);
        if (m_displayPending) {
            m_displayPending = false;
            applyDisplay();
        }

        processEvents();
        m_scenes.update(dt);
        m_scenes.applyPending();
        if (m_scenes.empty())
            m_running = false;

        m_window.clear(theme::Letterbox);
        m_window.setView(m_view);
        m_scenes.draw(m_window);
        m_window.display();
    }
    m_window.close();
    return 0;
}

void Application::processEvents()
{
    while (const std::optional event = m_window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            m_running = false;
            continue;
        }
        if (event->is<sf::Event::Resized>())
            updateView();

        m_scenes.handleEvent(toLogical(*event));
        m_scenes.applyPending();
    }
}

bool Application::saveSettings()
{
    return m_settings.save(Settings::defaultPath());
}

void Application::applyDisplay()
{
    if (m_settings.fullscreen) {
        m_window.create(sf::VideoMode::getDesktopMode(), "Stargate Command", sf::Style::Default, sf::State::Fullscreen);
    } else {
        m_window.create(sf::VideoMode({m_settings.width, m_settings.height}), "Stargate Command", sf::Style::Default);
        m_window.setMinimumSize(sf::Vector2u{800u, 450u});
    }
    m_window.setFramerateLimit(60);
    updateView();
}

void Application::updateView()
{
    // Keep the logical aspect ratio, adding bars on the sides or top/bottom.
    const sf::Vector2f size(m_window.getSize());
    const float windowRatio = size.x / size.y;
    const float logicalRatio = LogicalSize.x / LogicalSize.y;

    sf::FloatRect viewport({0.f, 0.f}, {1.f, 1.f});
    if (windowRatio > logicalRatio) {
        viewport.size.x = logicalRatio / windowRatio;
        viewport.position.x = (1.f - viewport.size.x) / 2.f;
    } else {
        viewport.size.y = windowRatio / logicalRatio;
        viewport.position.y = (1.f - viewport.size.y) / 2.f;
    }
    m_view.setViewport(viewport);
}

sf::Vector2i Application::toLogical(sf::Vector2i pixel) const
{
    const sf::Vector2f world = m_window.mapPixelToCoords(pixel, m_view);
    return {static_cast<int>(std::lround(world.x)), static_cast<int>(std::lround(world.y))};
}

sf::Event Application::toLogical(const sf::Event& event) const
{
    if (const auto* e = event.getIf<sf::Event::MouseMoved>())
        return sf::Event::MouseMoved{toLogical(e->position)};
    if (const auto* e = event.getIf<sf::Event::MouseButtonPressed>())
        return sf::Event::MouseButtonPressed{e->button, toLogical(e->position)};
    if (const auto* e = event.getIf<sf::Event::MouseButtonReleased>())
        return sf::Event::MouseButtonReleased{e->button, toLogical(e->position)};
    if (const auto* e = event.getIf<sf::Event::MouseWheelScrolled>())
        return sf::Event::MouseWheelScrolled{e->wheel, e->delta, toLogical(e->position)};
    return event;
}

} // namespace sgc
