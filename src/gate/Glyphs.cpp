#include "gate/Glyphs.hpp"

#include "gfx/Mesh.hpp"

#include <array>
#include <cassert>
#include <cmath>

namespace sgc::gate {

namespace {

struct GlyphDef {
    std::string_view name;
    GlyphShape shape;
};

Stroke circle(sf::Vector2f center, float radius, int segments = 14)
{
    Stroke stroke;
    for (int i = 0; i <= segments; ++i) {
        const float a = gfx::TwoPi * static_cast<float>(i) / static_cast<float>(segments);
        stroke.push_back(gfx::polar(center, a, radius));
    }
    return stroke;
}

// Order follows the symbol ring of the gate, glyph 0 at the top when the ring is at rest.
const std::array<GlyphDef, GlyphCount>& table()
{
    static const std::array<GlyphDef, GlyphCount> glyphs{{
        {"Point d'origine", {{{{-0.8f, 0.75f}, {0.f, -0.45f}, {0.8f, 0.75f}, {-0.8f, 0.75f}},
                              circle({0.f, -0.78f}, 0.17f)}}},
        {"Cratère", {{{{-0.8f, -0.5f}, {-0.4f, 0.2f}, {0.4f, 0.2f}, {0.8f, -0.5f}},
                      {{-0.4f, 0.2f}, {0.f, 0.8f}, {0.4f, 0.2f}}}}},
        {"Vierge", {{{{-0.9f, -0.6f}, {-0.4f, -0.2f}, {0.f, -0.4f}, {0.5f, 0.f}, {0.9f, -0.3f}},
                     {{-0.4f, -0.2f}, {-0.2f, 0.5f}, {0.3f, 0.8f}},
                     {{0.5f, 0.f}, {0.4f, 0.6f}}}}},
        {"Bouvier", {{{{0.f, 0.9f}, {-0.4f, 0.2f}, {-0.3f, -0.5f}, {0.f, -0.9f}, {0.3f, -0.5f},
                       {0.4f, 0.2f}, {0.f, 0.9f}}}}},
        {"Centaure", {{{{-0.8f, 0.8f}, {-0.4f, 0.1f}, {0.f, 0.3f}, {0.5f, -0.1f}, {0.8f, -0.7f}},
                       {{-0.4f, 0.1f}, {-0.6f, -0.6f}},
                       {{0.f, 0.3f}, {0.3f, 0.8f}}}}},
        {"Balance", {{{{-0.7f, 0.6f}, {-0.5f, -0.3f}, {0.4f, -0.6f}, {0.7f, 0.3f}},
                      {{-0.5f, -0.3f}, {0.7f, 0.3f}}}}},
        {"Tête du Serpent", {{{{-0.8f, 0.8f}, {-0.5f, 0.4f}, {-0.2f, 0.5f}, {0.1f, 0.f},
                               {0.f, -0.5f}, {0.4f, -0.8f}, {0.7f, -0.5f}}}}},
        {"Règle", {{{{-0.6f, 0.7f}, {-0.7f, -0.5f}, {0.5f, -0.7f}, {0.6f, 0.5f}, {-0.6f, 0.7f}}}}},
        {"Scorpion", {{{{0.8f, -0.8f}, {0.5f, -0.5f}, {0.2f, -0.3f}, {0.f, 0.1f}, {-0.1f, 0.5f},
                        {-0.4f, 0.8f}, {-0.8f, 0.6f}, {-0.7f, 0.3f}},
                       {{0.5f, -0.5f}, {0.9f, -0.3f}}}}},
        {"Couronne australe", {{{{-0.85f, -0.3f}, {-0.6f, 0.25f}, {-0.2f, 0.55f}, {0.3f, 0.55f},
                                 {0.7f, 0.25f}, {0.85f, -0.3f}}}}},
        {"Écu de Sobieski", {{{{-0.6f, -0.7f}, {0.6f, -0.6f}, {0.5f, 0.3f}, {-0.1f, 0.8f},
                               {-0.6f, 0.3f}, {-0.6f, -0.7f}}}}},
        {"Sagittaire", {{{{-0.7f, 0.4f}, {-0.6f, -0.2f}, {-0.1f, -0.4f}, {0.3f, -0.1f}, {0.7f, -0.5f}},
                         {{-0.1f, -0.4f}, {0.f, -0.8f}},
                         {{0.3f, -0.1f}, {0.2f, 0.6f}, {-0.7f, 0.4f}}}}},
        {"Aigle", {{{{-0.9f, 0.f}, {-0.3f, -0.1f}, {0.3f, -0.5f}, {0.8f, -0.8f}},
                    {{-0.3f, -0.1f}, {0.1f, 0.3f}, {0.3f, 0.9f}},
                    {{0.3f, -0.5f}, {0.6f, 0.f}}}}},
        {"Microscope", {{{{-0.5f, -0.8f}, {-0.5f, 0.8f}, {0.5f, 0.6f}, {0.5f, -0.4f}}}}},
        {"Capricorne", {{{{-0.8f, -0.5f}, {0.f, 0.7f}, {0.8f, -0.2f}, {0.3f, -0.4f}, {-0.8f, -0.5f}}}}},
        {"Poisson austral", {{{{-0.8f, 0.f}, {-0.3f, -0.5f}, {0.4f, -0.4f}, {0.8f, 0.1f},
                               {0.3f, 0.5f}, {-0.4f, 0.4f}, {-0.8f, 0.f}}}}},
        {"Petit Cheval", {{{{-0.6f, -0.6f}, {0.5f, -0.3f}, {0.4f, 0.6f}, {-0.5f, 0.5f}}}}},
        {"Verseau", {{{{-0.8f, -0.7f}, {-0.3f, -0.3f}, {0.1f, -0.5f}, {0.5f, -0.1f}},
                      {{0.1f, -0.5f}, {0.2f, 0.2f}, {-0.2f, 0.8f}},
                      {{0.2f, 0.2f}, {0.8f, 0.6f}}}}},
        {"Pégase", {{{{-0.5f, -0.5f}, {0.3f, -0.5f}, {0.3f, 0.3f}, {-0.5f, 0.3f}, {-0.5f, -0.5f}},
                     {{0.3f, 0.3f}, {0.8f, 0.75f}},
                     {{0.3f, -0.5f}, {0.85f, -0.8f}}}}},
        {"Sculpteur", {{{{-0.7f, 0.7f}, {-0.2f, -0.6f}, {0.3f, 0.2f}, {0.8f, -0.4f}}}}},
        {"Poissons", {{{{-0.9f, -0.8f}, {-0.4f, -0.4f}, {0.f, 0.7f}, {0.5f, 0.1f}, {0.9f, 0.2f}},
                       {{-0.9f, -0.8f}, {-0.55f, -0.9f}}}}},
        {"Andromède", {{{{-0.9f, 0.6f}, {-0.3f, 0.2f}, {0.3f, -0.1f}, {0.9f, -0.6f}},
                        {{-0.3f, 0.2f}, {-0.1f, -0.5f}},
                        {{0.3f, -0.1f}, {0.6f, 0.5f}}}}},
        {"Triangle", {{{{-0.7f, 0.5f}, {0.7f, 0.2f}, {-0.3f, -0.7f}, {-0.7f, 0.5f}}}}},
        {"Bélier", {{{{-0.8f, 0.3f}, {-0.1f, -0.3f}, {0.5f, -0.4f}, {0.8f, -0.1f}}}}},
        {"Persée", {{{{0.f, -0.9f}, {-0.1f, -0.3f}, {-0.5f, 0.2f}, {-0.6f, 0.8f}},
                     {{-0.1f, -0.3f}, {0.4f, 0.1f}, {0.6f, 0.8f}},
                     {{-0.1f, -0.3f}, {0.5f, -0.5f}}}}},
        {"Baleine", {{{{0.5f, -0.8f}, {0.8f, -0.5f}, {0.5f, -0.2f}, {0.2f, -0.5f}, {0.5f, -0.8f}},
                      {{0.5f, -0.2f}, {0.f, 0.3f}, {-0.6f, 0.2f}, {-0.8f, 0.7f}, {-0.2f, 0.8f},
                       {0.f, 0.3f}}}}},
        {"Taureau", {{{{-0.9f, -0.8f}, {-0.2f, 0.f}, {0.1f, 0.3f}, {0.3f, 0.f}},
                      {{0.1f, 0.3f}, {0.8f, 0.8f}},
                      {{0.3f, 0.f}, {0.9f, -0.5f}}}}},
        {"Cocher", {{{{0.f, -0.8f}, {0.7f, -0.3f}, {0.5f, 0.6f}, {-0.4f, 0.6f}, {-0.7f, -0.2f},
                      {0.f, -0.8f}}}}},
        {"Éridan", {{{{0.9f, -0.8f}, {0.4f, -0.6f}, {0.5f, -0.2f}, {0.f, 0.f}, {-0.4f, -0.2f},
                      {-0.6f, 0.3f}, {-0.2f, 0.6f}, {-0.8f, 0.9f}}}}},
        {"Orion", {{{{-0.5f, -0.8f}, {-0.15f, -0.05f}, {0.f, 0.f}, {0.15f, 0.05f}, {0.5f, -0.7f}},
                    {{-0.15f, -0.05f}, {-0.5f, 0.8f}},
                    {{0.15f, 0.05f}, {0.6f, 0.7f}}}}},
        {"Petit Chien", {{{{-0.7f, 0.5f}, {0.6f, -0.4f}, {0.8f, -0.75f}}}}},
        {"Licorne", {{{{-0.8f, 0.6f}, {-0.3f, 0.1f}, {0.2f, 0.2f}, {0.7f, -0.5f}},
                      {{-0.3f, 0.1f}, {-0.2f, -0.6f}}}}},
        {"Gémeaux", {{{{-0.6f, -0.8f}, {-0.5f, 0.f}, {-0.6f, 0.8f}},
                      {{0.3f, -0.8f}, {0.4f, 0.f}, {0.5f, 0.8f}},
                      {{-0.6f, -0.8f}, {0.3f, -0.8f}}}}},
        {"Hydre", {{{{-0.9f, -0.6f}, {-0.7f, -0.85f}, {-0.5f, -0.5f}, {-0.3f, 0.f}, {0.1f, 0.2f},
                     {0.4f, 0.f}, {0.7f, 0.4f}, {0.9f, 0.8f}}}}},
        {"Lynx", {{{{-0.8f, 0.8f}, {-0.4f, 0.3f}, {-0.1f, 0.4f}, {0.2f, -0.2f}, {0.5f, -0.3f},
                    {0.8f, -0.8f}}}}},
        {"Cancer", {{{{-0.7f, -0.8f}, {0.f, 0.f}, {0.7f, -0.7f}}, {{0.f, 0.f}, {0.f, 0.8f}}}}},
        {"Sextant", {{{{-0.6f, -0.4f}, {0.6f, -0.6f}, {0.3f, 0.7f}}}}},
        {"Petit Lion", {{{{-0.8f, 0.3f}, {-0.2f, -0.3f}, {0.4f, -0.2f}, {0.8f, 0.4f}, {-0.8f, 0.3f}}}}},
        {"Lion", {{{{0.2f, -0.4f}, {0.4f, -0.8f}, {0.8f, -0.7f}, {0.7f, -0.3f}, {0.4f, 0.f},
                    {0.3f, 0.4f}},
                   {{0.3f, 0.4f}, {-0.6f, 0.3f}, {-0.9f, 0.6f}},
                   {{0.4f, 0.f}, {-0.5f, -0.1f}, {-0.6f, 0.3f}}}}},
    }};
    return glyphs;
}

} // namespace

const GlyphShape& glyphShape(int index)
{
    assert(index >= 0 && index < GlyphCount);
    return table()[static_cast<std::size_t>(index)].shape;
}

std::string_view glyphName(int index)
{
    assert(index >= 0 && index < GlyphCount);
    return table()[static_cast<std::size_t>(index)].name;
}

void appendGlyph(sf::VertexArray& va, int index, sf::Vector2f center, float halfSize,
                 float rotation, float strokeWidth, sf::Color color)
{
    const float c = std::cos(rotation);
    const float s = std::sin(rotation);
    auto map = [&](sf::Vector2f p) {
        p *= halfSize;
        return center + sf::Vector2f(p.x * c - p.y * s, p.x * s + p.y * c);
    };

    const bool isCircle = index == PointOfOrigin; // only the origin has a closed curve
    for (std::size_t k = 0; k < glyphShape(index).strokes.size(); ++k) {
        const auto& stroke = glyphShape(index).strokes[k];
        for (std::size_t i = 1; i < stroke.size(); ++i)
            gfx::appendLine(va, map(stroke[i - 1]), map(stroke[i]), strokeWidth, color);

        // Stars on the vertices, except along the sun circle of the point of origin.
        const bool sun = isCircle && k == 1;
        for (std::size_t i = 0; i < stroke.size(); ++i) {
            if (sun)
                gfx::appendDisc(va, map(stroke[i]), strokeWidth * 0.5f, color, 6);
            else
                gfx::appendDisc(va, map(stroke[i]), strokeWidth * 1.1f, color, 10);
        }
    }
}

} // namespace sgc::gate
