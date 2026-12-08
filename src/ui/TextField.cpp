#include "ui/TextField.hpp"

#include "ui/Draw.hpp"
#include "ui/Theme.hpp"

#include <SFML/Graphics/RectangleShape.hpp>

#include <algorithm>
#include <cmath>

namespace sgc::ui {

namespace {
constexpr float TextInset = 10.f;
constexpr float BlinkPeriod = 1.f;
} // namespace

TextField::TextField(const sf::Font& font, sf::String placeholder)
    : m_font(font)
    , m_placeholder(std::move(placeholder))
{
}

void TextField::setText(sf::String text)
{
    if (text.getSize() > m_maxLength)
        text.erase(m_maxLength, text.getSize() - m_maxLength);
    m_text = std::move(text);
    m_caret = m_text.getSize();
    changed();
}

void TextField::changed()
{
    m_blink = 0.f;
    if (m_onChange)
        m_onChange(m_text);
}

bool TextField::handleEvent(const sf::Event& event)
{
    if (!isVisible() || !isEnabled())
        return false;

    if (const auto* e = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (e->button != sf::Mouse::Button::Left)
            return false;
        setFocused(contains(e->position));
        m_blink = 0.f;
        return isFocused();
    }

    if (!isFocused())
        return false;

    if (const auto* e = event.getIf<sf::Event::TextEntered>()) {
        const char32_t c = e->unicode;
        if (c < 32 || c == 127) // control characters are handled through KeyPressed
            return true;
        if (m_text.getSize() < m_maxLength) {
            m_text.insert(m_caret, sf::String(c));
            ++m_caret;
            changed();
        }
        return true;
    }

    if (const auto* e = event.getIf<sf::Event::KeyPressed>()) {
        switch (e->code) {
        case sf::Keyboard::Key::Backspace:
            if (m_caret > 0) {
                m_text.erase(--m_caret);
                changed();
            }
            return true;
        case sf::Keyboard::Key::Delete:
            if (m_caret < m_text.getSize()) {
                m_text.erase(m_caret);
                changed();
            }
            return true;
        case sf::Keyboard::Key::Left:
            m_caret = m_caret > 0 ? m_caret - 1 : 0;
            m_blink = 0.f;
            return true;
        case sf::Keyboard::Key::Right:
            m_caret = std::min(m_caret + 1, m_text.getSize());
            m_blink = 0.f;
            return true;
        case sf::Keyboard::Key::Home:
            m_caret = 0;
            m_blink = 0.f;
            return true;
        case sf::Keyboard::Key::End:
            m_caret = m_text.getSize();
            m_blink = 0.f;
            return true;
        case sf::Keyboard::Key::Enter:
            if (m_onSubmit)
                m_onSubmit(m_text);
            return true;
        case sf::Keyboard::Key::Escape:
            setFocused(false);
            return true;
        default:
            return true; // swallow keys while typing
        }
    }
    return false;
}

void TextField::update(float dt)
{
    m_blink = std::fmod(m_blink + dt, BlinkPeriod);
}

void TextField::draw(sf::RenderTarget& target) const
{
    if (!isVisible())
        return;

    const auto& b = bounds();
    drawFrame(target, b, theme::FieldFill, isFocused() ? theme::FrameFocus : theme::FrameDim, 0.f,
              1.f);

    const sf::Vector2f anchor{b.position.x + TextInset, b.position.y + b.size.y / 2.f};
    const float maxWidth = b.size.x - 2.f * TextInset;

    if (m_text.isEmpty() && !isFocused()) {
        drawText(target, m_font, elide(m_font, m_placeholder, theme::FontNormal, maxWidth),
                 theme::FontNormal, anchor, theme::TextDim);
        return;
    }

    // Scroll the text horizontally so the caret always stays visible, then draw
    // only the characters that fit entirely inside the field.
    const float caretX = textWidth(m_font, m_text.substring(0, m_caret), theme::FontNormal);
    const float offset = std::max(0.f, caretX - maxWidth);

    std::size_t first = 0;
    float firstX = 0.f;
    while (first < m_text.getSize() && firstX < offset - 0.5f)
        firstX = textWidth(m_font, m_text.substring(0, ++first), theme::FontNormal);

    std::size_t count = 0;
    while (first + count < m_text.getSize()
           && textWidth(m_font, m_text.substring(first, count + 1), theme::FontNormal)
                  <= maxWidth - (firstX - offset) + 0.5f)
        ++count;

    drawText(target, m_font, m_text.substring(first, count), theme::FontNormal,
             {anchor.x + firstX - offset, anchor.y}, isEnabled() ? theme::Text : theme::TextDisabled);

    if (isFocused() && m_blink < BlinkPeriod / 2.f) {
        sf::RectangleShape caret({2.f, static_cast<float>(theme::FontNormal) + 2.f});
        caret.setOrigin({0.f, caret.getSize().y / 2.f});
        caret.setPosition({anchor.x + caretX - offset, anchor.y});
        caret.setFillColor(theme::Accent);
        target.draw(caret);
    }
}

} // namespace sgc::ui
