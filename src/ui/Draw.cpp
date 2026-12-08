#include "ui/Draw.hpp"

#include <algorithm>
#include <cmath>

namespace sgc::ui {

sf::String utf8(std::string_view text)
{
    return sf::String::fromUtf8(text.begin(), text.end());
}

sf::ConvexShape chamferedRect(const sf::FloatRect& rect, float chamfer)
{
    const float l = rect.position.x;
    const float t = rect.position.y;
    const float r = l + rect.size.x;
    const float b = t + rect.size.y;

    sf::ConvexShape shape(6);
    shape.setPoint(0, {l + chamfer, t});
    shape.setPoint(1, {r, t});
    shape.setPoint(2, {r, b - chamfer});
    shape.setPoint(3, {r - chamfer, b});
    shape.setPoint(4, {l, b});
    shape.setPoint(5, {l, t + chamfer});
    return shape;
}

void drawFrame(sf::RenderTarget& target, const sf::FloatRect& rect, sf::Color fill,
               sf::Color outline, float chamfer, float thickness)
{
    // Outline drawn inside the rectangle so frames never exceed their bounds.
    const sf::FloatRect inner({rect.position.x + thickness, rect.position.y + thickness},
                              {rect.size.x - 2.f * thickness, rect.size.y - 2.f * thickness});
    auto shape = chamferedRect(inner, std::max(0.f, chamfer - thickness / 2.f));
    shape.setFillColor(fill);
    shape.setOutlineColor(outline);
    shape.setOutlineThickness(thickness);
    target.draw(shape);
}

sf::Text makeText(const sf::Font& font, const sf::String& string, unsigned size,
                  sf::Vector2f anchor, sf::Color color, Align align)
{
    sf::Text text(font, string, size);
    text.setFillColor(color);

    // Centre vertically on the cap height so every label shares the same baseline.
    const sf::FloatRect cap = font.getGlyph(U'H', size, false).bounds;
    const float originY = static_cast<float>(size) + cap.position.y + cap.size.y / 2.f;

    const float width = text.getLocalBounds().position.x + text.getLocalBounds().size.x;
    float originX = 0.f;
    if (align == Align::Center)
        originX = width / 2.f;
    else if (align == Align::Right)
        originX = width;

    text.setOrigin({std::round(originX), std::round(originY)});
    text.setPosition({std::round(anchor.x), std::round(anchor.y)});
    return text;
}

void drawText(sf::RenderTarget& target, const sf::Font& font, const sf::String& string,
              unsigned size, sf::Vector2f anchor, sf::Color color, Align align)
{
    target.draw(makeText(font, string, size, anchor, color, align));
}

float textWidth(const sf::Font& font, const sf::String& string, unsigned size)
{
    float width = 0.f;
    char32_t previous = 0;
    for (const char32_t c : string) {
        if (previous != 0)
            width += font.getKerning(previous, c, size);
        width += font.getGlyph(c, size, false).advance;
        previous = c;
    }
    return width;
}

sf::String elide(const sf::Font& font, const sf::String& string, unsigned size, float maxWidth)
{
    sf::Text text(font, string, size);
    if (text.getLocalBounds().size.x <= maxWidth)
        return string;

    const sf::String ellipsis = "...";
    sf::String result = string;
    while (!result.isEmpty()) {
        result.erase(result.getSize() - 1);
        text.setString(result + ellipsis);
        if (text.getLocalBounds().size.x <= maxWidth)
            return result + ellipsis;
    }
    return ellipsis;
}

} // namespace sgc::ui
