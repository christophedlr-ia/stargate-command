#pragma once

#include <SFML/Graphics/ConvexShape.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/System/String.hpp>

#include <string_view>

/// Small drawing helpers shared by widgets and scenes.
namespace sgc::ui {

enum class Align { Left, Center, Right };

/// Converts UTF-8 source text (French UI strings) to an sf::String.
[[nodiscard]] sf::String utf8(std::string_view text);

/// Rectangle with its top-left and bottom-right corners cut at 45 degrees.
[[nodiscard]] sf::ConvexShape chamferedRect(const sf::FloatRect& rect, float chamfer);

/// Draws a chamfered box with a fill and an outline.
void drawFrame(sf::RenderTarget& target, const sf::FloatRect& rect, sf::Color fill,
               sf::Color outline, float chamfer, float thickness);

/// Builds a text object vertically centred on `y`, aligned horizontally on `x`.
[[nodiscard]] sf::Text makeText(const sf::Font& font, const sf::String& string, unsigned size,
                                sf::Vector2f anchor, sf::Color color, Align align = Align::Left);

void drawText(sf::RenderTarget& target, const sf::Font& font, const sf::String& string,
              unsigned size, sf::Vector2f anchor, sf::Color color, Align align = Align::Left);

/// Horizontal advance of `string` (sum of glyph advances and kerning).
[[nodiscard]] float textWidth(const sf::Font& font, const sf::String& string, unsigned size);

/// Shortens `string` with an ellipsis so it fits within `maxWidth` pixels.
[[nodiscard]] sf::String elide(const sf::Font& font, const sf::String& string, unsigned size,
                               float maxWidth);

} // namespace sgc::ui
