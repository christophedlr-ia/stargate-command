#include "ui/Button.hpp"

#include "ui/Draw.hpp"
#include "ui/Theme.hpp"

namespace sgc::ui {

Button::Button(const sf::Font& font, sf::String label, Style style)
    : m_font(font)
    , m_label(std::move(label))
    , m_style(style)
{
}

bool Button::handleEvent(const sf::Event& event)
{
    if (!isVisible() || !isEnabled()) {
        m_hovered = m_pressed = false;
        return false;
    }

    if (const auto* e = event.getIf<sf::Event::MouseMoved>()) {
        m_hovered = contains(e->position);
        return false;
    }
    if (const auto* e = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (e->button == sf::Mouse::Button::Left && contains(e->position)) {
            m_pressed = true;
            return true;
        }
        return false;
    }
    if (const auto* e = event.getIf<sf::Event::MouseButtonReleased>()) {
        if (e->button != sf::Mouse::Button::Left || !m_pressed)
            return false;
        m_pressed = false;
        if (contains(e->position) && m_onClick)
            m_onClick();
        return true;
    }
    return false;
}

void Button::draw(sf::RenderTarget& target) const
{
    if (!isVisible())
        return;

    sf::Color accent = theme::Frame;
    if (m_style == Style::Accent)
        accent = theme::Accent;
    else if (m_style == Style::Danger)
        accent = theme::Danger;

    sf::Color fill = theme::ButtonFill;
    sf::Color outline = accent;
    sf::Color text = theme::Text;

    if (!isEnabled()) {
        outline = theme::FrameDim;
        text = theme::TextDisabled;
    } else if (m_pressed && m_hovered) {
        fill = theme::ButtonPressed;
    } else if (m_hovered) {
        fill = m_style == Style::Danger ? theme::DangerDim : theme::ButtonHover;
    }

    const auto& b = bounds();
    drawFrame(target, b, fill, outline, theme::Chamfer * 0.8f, theme::FrameThickness);
    drawText(target, m_font, elide(m_font, m_label, theme::FontNormal, b.size.x - 16.f),
             theme::FontNormal, b.getCenter(), text, Align::Center);
}

} // namespace sgc::ui
