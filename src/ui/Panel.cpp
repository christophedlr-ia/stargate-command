#include "ui/Panel.hpp"

#include "ui/Draw.hpp"
#include "ui/Theme.hpp"

#include <SFML/Graphics/RectangleShape.hpp>

namespace sgc::ui {

Panel::Panel(const sf::Font& font, sf::String title)
    : m_font(font)
    , m_title(std::move(title))
    , m_accent(theme::Accent)
{
}

sf::FloatRect Panel::contentArea() const
{
    const auto& b = bounds();
    return {{b.position.x + theme::Padding, b.position.y + theme::HeaderHeight + theme::Padding},
            {b.size.x - 2.f * theme::Padding,
             b.size.y - theme::HeaderHeight - 2.f * theme::Padding}};
}

void Panel::draw(sf::RenderTarget& target) const
{
    if (!isVisible())
        return;

    const auto& b = bounds();
    drawFrame(target, b, theme::Panel, theme::Frame, theme::Chamfer, theme::FrameThickness);

    // Header strip, inset so it stays inside the chamfered frame.
    const float inset = theme::FrameThickness + 1.f;
    const sf::FloatRect header({b.position.x + inset, b.position.y + inset},
                               {b.size.x - 2.f * inset, theme::HeaderHeight - inset});
    auto headerShape = chamferedRect(header, theme::Chamfer - inset);
    headerShape.setFillColor(theme::PanelHeader);
    target.draw(headerShape);

    // Small accent marker before the title.
    sf::RectangleShape marker({4.f, theme::HeaderHeight - 14.f});
    marker.setPosition({b.position.x + theme::Chamfer + 4.f, b.position.y + 8.f});
    marker.setFillColor(m_accent);
    target.draw(marker);

    drawText(target, m_font, m_title, theme::FontSmall,
             {b.position.x + theme::Chamfer + 16.f, b.position.y + theme::HeaderHeight / 2.f + 1.f},
             theme::Text);

    // Separator under the header.
    sf::RectangleShape line({b.size.x - 2.f * inset, 1.f});
    line.setPosition({b.position.x + inset, b.position.y + theme::HeaderHeight});
    line.setFillColor(theme::FrameDim);
    target.draw(line);
}

} // namespace sgc::ui
