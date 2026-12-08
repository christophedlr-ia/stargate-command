#pragma once

#include "ui/Widget.hpp"

#include <SFML/Graphics/Font.hpp>
#include <SFML/System/String.hpp>

#include <cstddef>
#include <functional>

namespace sgc::ui {

/// Single-line text input. Gains focus on click; supports caret movement,
/// Backspace/Delete, Home/End, and Enter to submit.
class TextField : public Widget {
public:
    explicit TextField(const sf::Font& font, sf::String placeholder = {});

    void setText(sf::String text);
    [[nodiscard]] const sf::String& text() const { return m_text; }

    void setMaxLength(std::size_t length) { m_maxLength = length; }
    void setPlaceholder(sf::String placeholder) { m_placeholder = std::move(placeholder); }

    void setOnChange(std::function<void(const sf::String&)> callback) { m_onChange = std::move(callback); }
    void setOnSubmit(std::function<void(const sf::String&)> callback) { m_onSubmit = std::move(callback); }

    bool handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& target) const override;

private:
    void changed();

    const sf::Font& m_font;
    sf::String m_text;
    sf::String m_placeholder;
    std::size_t m_caret = 0;
    std::size_t m_maxLength = 64;
    float m_blink = 0.f;

    std::function<void(const sf::String&)> m_onChange;
    std::function<void(const sf::String&)> m_onSubmit;
};

} // namespace sgc::ui
