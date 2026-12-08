#pragma once

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/VertexArray.hpp>
#include <SFML/System/Vector2.hpp>

#include <cmath>
#include <functional>
#include <numbers>

/// Procedural mesh helpers. Every function appends triangles to a VertexArray
/// whose primitive type must be sf::PrimitiveType::Triangles.
namespace sgc::gfx {

inline constexpr float Pi = std::numbers::pi_v<float>;
inline constexpr float TwoPi = 2.f * Pi;

[[nodiscard]] inline float toRadians(float degrees) { return degrees * Pi / 180.f; }

/// Unit vector for an angle measured from "up", clockwise (screen y goes down).
[[nodiscard]] inline sf::Vector2f direction(float radians)
{
    return {std::sin(radians), -std::cos(radians)};
}

[[nodiscard]] inline sf::Vector2f polar(sf::Vector2f center, float radians, float radius)
{
    return center + direction(radians) * radius;
}

/// Multiplies the RGB channels by `factor`, keeping alpha.
[[nodiscard]] sf::Color shade(sf::Color color, float factor);
[[nodiscard]] sf::Color lerp(sf::Color a, sf::Color b, float t);
[[nodiscard]] sf::Color withAlpha(sf::Color color, float alpha);

void appendTriangle(sf::VertexArray& va, sf::Vector2f a, sf::Vector2f b, sf::Vector2f c,
                    sf::Color color);
/// Quad a-b-c-d given in perimeter order.
void appendQuad(sf::VertexArray& va, sf::Vector2f a, sf::Vector2f b, sf::Vector2f c,
                sf::Vector2f d, sf::Color color);
/// Segment drawn as a rectangle of the given thickness.
void appendLine(sf::VertexArray& va, sf::Vector2f a, sf::Vector2f b, float thickness,
                sf::Color color);
void appendDisc(sf::VertexArray& va, sf::Vector2f center, float radius, sf::Color color,
                int segments = 24);

/// Colour of a ring vertex from its angle (radians, from up, clockwise) and edge.
using RingColor = std::function<sf::Color(float angle, bool outerEdge)>;

/// Annulus between two radii, coloured per vertex.
void appendRing(sf::VertexArray& va, sf::Vector2f center, float innerRadius, float outerRadius,
                int segments, const RingColor& color);
void appendRing(sf::VertexArray& va, sf::Vector2f center, float innerRadius, float outerRadius,
                int segments, sf::Color color);

/// Portion of an annulus between two angles (radians, from up, clockwise).
void appendSector(sf::VertexArray& va, sf::Vector2f center, float innerRadius, float outerRadius,
                  float startAngle, float endAngle, sf::Color color, int steps = 8);
/// Outline of an annular sector.
void appendSectorOutline(sf::VertexArray& va, sf::Vector2f center, float innerRadius,
                         float outerRadius, float startAngle, float endAngle, float thickness,
                         sf::Color color, int steps = 8);

/// Disc fading from `color` at the centre to transparent at `radius`.
void appendGlow(sf::VertexArray& va, sf::Vector2f center, float radius, sf::Color color,
                int segments = 32);

} // namespace sgc::gfx
