#pragma once

#include "ui/Widget.hpp"

#include <SFML/Graphics/Font.hpp>
#include <SFML/System/String.hpp>

#include <functional>

namespace sgc::ui {

class Button : public Widget {
public:
    enum class Style { Normal, Accent, Danger };

    Button(const sf::Font& font, sf::String label, Style style = Style::Normal);

    void setLabel(sf::String label) { m_label = std::move(label); }
    void setStyle(Style style) { m_style = style; }
    void setOnClick(std::function<void()> callback) { m_onClick = std::move(callback); }

    bool handleEvent(const sf::Event& event) override;
    void draw(sf::RenderTarget& target) const override;

private:
    const sf::Font& m_font;
    sf::String m_label;
    Style m_style;
    std::function<void()> m_onClick;
    bool m_hovered = false;
    bool m_pressed = false;
};

} // namespace sgc::ui
