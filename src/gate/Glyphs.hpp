#pragma once

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/VertexArray.hpp>
#include <SFML/System/Vector2.hpp>

#include <string_view>
#include <vector>

/// The 39 gate glyphs. Each one is a stylised constellation drawn as strokes
/// (polylines) in a normalised box [-1, 1] x [-1, 1], y pointing down.
namespace sgc::gate {

inline constexpr int GlyphCount = 39;
/// Glyph 0 is the point of origin of the local gate (Earth).
inline constexpr int PointOfOrigin = 0;

using Stroke = std::vector<sf::Vector2f>;

struct GlyphShape {
    std::vector<Stroke> strokes;
};

[[nodiscard]] const GlyphShape& glyphShape(int index);

/// French display name (UTF-8).
[[nodiscard]] std::string_view glyphName(int index);

/// Appends the glyph as triangles. `halfSize` is the pixel size of the
/// normalised unit, `rotation` (radians, clockwise) turns the glyph's top
/// towards direction(rotation).
void appendGlyph(sf::VertexArray& va, int index, sf::Vector2f center, float halfSize,
                 float rotation, float strokeWidth, sf::Color color);

} // namespace sgc::gate
