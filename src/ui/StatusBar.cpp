#include "ui/StatusBar.hpp"

#include "ui/Draw.hpp"
#include "ui/Theme.hpp"

#include <SFML/Graphics/RectangleShape.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <ctime>

namespace sgc::ui {

namespace {

constexpr float FlashDuration = 0.6f;

sf::String localTime()
{
    const std::time_t now = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &now);
#else
    localtime_r(&now, &tm);
#endif
    std::array<char, 16> buffer{};
    std::strftime(buffer.data(), buffer.size(), "%H:%M:%S", &tm);
    return buffer.data();
}

sf::Color levelColor(StatusBar::Level level)
{
    switch (level) {
    case StatusBar::Level::Success:
        return theme::Ok;
    case StatusBar::Level::Warning:
        return theme::Warning;
    case StatusBar::Level::Error:
        return theme::Danger;
    case StatusBar::Level::Info:
        break;
    }
    return theme::Text;
}

sf::Color mix(sf::Color a, sf::Color b, float t)
{
    auto lerp = [t](std::uint8_t x, std::uint8_t y) {
        return static_cast<std::uint8_t>(static_cast<float>(x) + (static_cast<float>(y) - static_cast<float>(x)) * t);
    };
    return {lerp(a.r, b.r), lerp(a.g, b.g), lerp(a.b, b.b), lerp(a.a, b.a)};
}

} // namespace

StatusBar::StatusBar(const sf::Font& font)
    : m_font(font)
{
}

void StatusBar::setMessage(sf::String message, Level level)
{
    m_message = std::move(message);
    m_level = level;
    m_flash = FlashDuration;
}

void StatusBar::update(float dt)
{
    m_flash = std::max(0.f, m_flash - dt);
}

void StatusBar::draw(sf::RenderTarget& target) const
{
    if (!isVisible())
        return;

    const auto& b = bounds();
    const sf::Color color = levelColor(m_level);

    sf::RectangleShape bg(b.size);
    bg.setPosition(b.position);
    bg.setFillColor(mix(theme::Panel, color, 0.25f * m_flash / FlashDuration));
    target.draw(bg);

    sf::RectangleShape line({b.size.x, theme::FrameThickness});
    line.setPosition(b.position);
    line.setFillColor(theme::Frame);
    target.draw(line);

    const float midY = b.position.y + b.size.y / 2.f + 1.f;

    // Level indicator square.
    sf::RectangleShape led({10.f, 10.f});
    led.setOrigin({5.f, 5.f});
    led.setPosition({b.position.x + 20.f, midY});
    led.setFillColor(color);
    target.draw(led);

    const auto clock = localTime();
    const float clockX = b.position.x + b.size.x - 16.f;
    drawText(target, m_font, clock, theme::FontNormal, {clockX, midY}, theme::Accent, Align::Right);

    if (!m_state.isEmpty())
        drawText(target, m_font, m_state, theme::FontNormal, {b.position.x + b.size.x * 0.62f, midY},
                 theme::TextDim, Align::Center);

    const float messageMax = b.size.x * 0.5f;
    drawText(target, m_font, elide(m_font, m_message, theme::FontNormal, messageMax),
             theme::FontNormal, {b.position.x + 36.f, midY}, color);
}

} // namespace sgc::ui
