#pragma once

#include "ui/Widget.hpp"

#include <SFML/Graphics/Font.hpp>
#include <SFML/System/String.hpp>

namespace sgc::ui {

/// Framed area with a title header. Purely decorative: it does not own children.
class Panel : public Widget {
public:
    Panel(const sf::Font& font, sf::String title);

    void setTitle(sf::String title) { m_title = std::move(title); }
    void setAccent(sf::Color color) { m_accent = color; }

    /// Area available for content, below the header and inside the padding.
    [[nodiscard]] sf::FloatRect contentArea() const;

    void draw(sf::RenderTarget& target) const override;

private:
    const sf::Font& m_font;
    sf::String m_title;
    sf::Color m_accent;
};

} // namespace sgc::ui
