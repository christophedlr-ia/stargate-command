#include "gfx/Mesh.hpp"

#include <algorithm>
#include <cstdint>

namespace sgc::gfx {

namespace {
std::uint8_t channel(float value)
{
    return static_cast<std::uint8_t>(std::clamp(value, 0.f, 255.f));
}
} // namespace

sf::Color shade(sf::Color color, float factor)
{
    return {channel(static_cast<float>(color.r) * factor), channel(static_cast<float>(color.g) * factor),
            channel(static_cast<float>(color.b) * factor), color.a};
}

sf::Color lerp(sf::Color a, sf::Color b, float t)
{
    t = std::clamp(t, 0.f, 1.f);
    auto mix = [t](std::uint8_t x, std::uint8_t y) {
        return channel(static_cast<float>(x) + (static_cast<float>(y) - static_cast<float>(x)) * t);
    };
    return {mix(a.r, b.r), mix(a.g, b.g), mix(a.b, b.b), mix(a.a, b.a)};
}

sf::Color withAlpha(sf::Color color, float alpha)
{
    color.a = channel(alpha * 255.f);
    return color;
}

void appendTriangle(sf::VertexArray& va, sf::Vector2f a, sf::Vector2f b, sf::Vector2f c,
                    sf::Color color)
{
    va.append({a, color});
    va.append({b, color});
    va.append({c, color});
}

void appendQuad(sf::VertexArray& va, sf::Vector2f a, sf::Vector2f b, sf::Vector2f c,
                sf::Vector2f d, sf::Color color)
{
    appendTriangle(va, a, b, c, color);
    appendTriangle(va, a, c, d, color);
}

void appendLine(sf::VertexArray& va, sf::Vector2f a, sf::Vector2f b, float thickness,
                sf::Color color)
{
    const sf::Vector2f delta = b - a;
    const float length = delta.length();
    if (length <= 0.f)
        return;
    const sf::Vector2f normal = sf::Vector2f(-delta.y, delta.x) / length * (thickness / 2.f);
    appendQuad(va, a + normal, b + normal, b - normal, a - normal, color);
}

void appendDisc(sf::VertexArray& va, sf::Vector2f center, float radius, sf::Color color,
                int segments)
{
    for (int i = 0; i < segments; ++i) {
        const float a0 = TwoPi * static_cast<float>(i) / static_cast<float>(segments);
        const float a1 = TwoPi * static_cast<float>(i + 1) / static_cast<float>(segments);
        appendTriangle(va, center, polar(center, a0, radius), polar(center, a1, radius), color);
    }
}

void appendRing(sf::VertexArray& va, sf::Vector2f center, float innerRadius, float outerRadius,
                int segments, const RingColor& color)
{
    for (int i = 0; i < segments; ++i) {
        const float a0 = TwoPi * static_cast<float>(i) / static_cast<float>(segments);
        const float a1 = TwoPi * static_cast<float>(i + 1) / static_cast<float>(segments);
        const sf::Vertex i0{polar(center, a0, innerRadius), color(a0, false)};
        const sf::Vertex o0{polar(center, a0, outerRadius), color(a0, true)};
        const sf::Vertex i1{polar(center, a1, innerRadius), color(a1, false)};
        const sf::Vertex o1{polar(center, a1, outerRadius), color(a1, true)};
        va.append(i0);
        va.append(o0);
        va.append(o1);
        va.append(i0);
        va.append(o1);
        va.append(i1);
    }
}

void appendRing(sf::VertexArray& va, sf::Vector2f center, float innerRadius, float outerRadius,
                int segments, sf::Color color)
{
    appendRing(va, center, innerRadius, outerRadius, segments,
               [color](float, bool) { return color; });
}

void appendSector(sf::VertexArray& va, sf::Vector2f center, float innerRadius, float outerRadius,
                  float startAngle, float endAngle, sf::Color color, int steps)
{
    for (int i = 0; i < steps; ++i) {
        const float a0 = startAngle + (endAngle - startAngle) * static_cast<float>(i) / static_cast<float>(steps);
        const float a1 = startAngle + (endAngle - startAngle) * static_cast<float>(i + 1) / static_cast<float>(steps);
        appendQuad(va, polar(center, a0, innerRadius), polar(center, a0, outerRadius),
                   polar(center, a1, outerRadius), polar(center, a1, innerRadius), color);
    }
}

void appendSectorOutline(sf::VertexArray& va, sf::Vector2f center, float innerRadius,
                         float outerRadius, float startAngle, float endAngle, float thickness,
                         sf::Color color, int steps)
{
    for (int i = 0; i < steps; ++i) {
        const float a0 = startAngle + (endAngle - startAngle) * static_cast<float>(i) / static_cast<float>(steps);
        const float a1 = startAngle + (endAngle - startAngle) * static_cast<float>(i + 1) / static_cast<float>(steps);
        appendLine(va, polar(center, a0, innerRadius), polar(center, a1, innerRadius), thickness, color);
        appendLine(va, polar(center, a0, outerRadius), polar(center, a1, outerRadius), thickness, color);
    }
    appendLine(va, polar(center, startAngle, innerRadius), polar(center, startAngle, outerRadius), thickness, color);
    appendLine(va, polar(center, endAngle, innerRadius), polar(center, endAngle, outerRadius), thickness, color);
}

void appendGlow(sf::VertexArray& va, sf::Vector2f center, float radius, sf::Color color,
                int segments)
{
    const sf::Color edge = withAlpha(color, 0.f);
    for (int i = 0; i < segments; ++i) {
        const float a0 = TwoPi * static_cast<float>(i) / static_cast<float>(segments);
        const float a1 = TwoPi * static_cast<float>(i + 1) / static_cast<float>(segments);
        va.append({center, color});
        va.append({polar(center, a0, radius), edge});
        va.append({polar(center, a1, radius), edge});
    }
}

} // namespace sgc::gfx
