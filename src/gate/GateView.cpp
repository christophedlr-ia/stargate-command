#include "gate/GateView.hpp"

#include "gate/GateTheme.hpp"
#include "gate/Glyphs.hpp"
#include "gfx/Mesh.hpp"

#include <SFML/Graphics/RenderStates.hpp>

#include <cmath>

namespace sgc::gate {

using namespace gfx;

namespace {

constexpr int RingSegments = 180;

/// Light comes from the top-left: returns -1 (in shadow) .. 1 (facing the light).
float lighting(float angle)
{
    return std::cos(angle - toRadians(-45.f));
}

} // namespace

GateView::GateView()
{
    rebuild();
}

void GateView::setGeometry(sf::Vector2f center, float radius)
{
    m_center = center;
    m_radius = radius;
    rebuild();
}

sf::Vector2f GateView::at(float angle, float radial, float tangential) const
{
    const sf::Vector2f u = direction(angle);
    const sf::Vector2f t{-u.y, u.x}; // clockwise tangent
    return m_center + u * (radial * m_radius) + t * (tangential * m_radius);
}

void GateView::rebuild()
{
    m_outer.clear();
    m_symbols.clear();
    m_rim.clear();
    buildOuterRing();
    buildSymbolRing();
    buildInnerRim();
}

void GateView::buildOuterRing()
{
    const float r = m_radius;
    using geometry::OuterBevel;
    using geometry::OuterFace;
    using geometry::OuterRadius;
    using geometry::TrackOuter;

    // Outer bevel catches the light on the top-left.
    appendRing(m_outer, m_center, OuterBevel * r, OuterRadius * r, RingSegments,
               [](float a, bool outer) {
                   const float l = lighting(a);
                   return shade(colors::Metal, outer ? 1.f + 0.45f * l : 1.f + 0.2f * l);
               });
    // Flat face.
    appendRing(m_outer, m_center, OuterFace * r, OuterBevel * r, RingSegments,
               [](float a, bool) { return shade(colors::Metal, 0.95f + 0.12f * lighting(a)); });
    // Inner wall going down to the symbol track, in shadow on the top-left.
    appendRing(m_outer, m_center, TrackOuter * r, OuterFace * r, RingSegments,
               [](float a, bool outer) {
                   const float l = lighting(a);
                   return shade(colors::MetalDark, outer ? 1.f - 0.3f * l : 0.8f - 0.2f * l);
               });

    // Grooves every 10 degrees and decorative blocks between chevrons.
    for (int i = 0; i < 36; ++i) {
        const float a = toRadians(static_cast<float>(i) * 10.f);
        appendLine(m_outer, at(a, OuterFace + 0.005f), at(a, OuterBevel - 0.005f), r * 0.006f,
                   shade(colors::MetalDark, 0.7f));
    }
    for (int i = 0; i < 9; ++i) {
        const float a = toRadians(20.f + static_cast<float>(i) * 40.f);
        const float l = lighting(a);
        const float w = 0.045f;
        appendQuad(m_outer, at(a, OuterBevel - 0.01f, -w), at(a, OuterBevel - 0.01f, w),
                   at(a, OuterFace + 0.01f, w * 0.8f), at(a, OuterFace + 0.01f, -w * 0.8f),
                   shade(colors::MetalDark, 1.05f + 0.15f * l));
        appendLine(m_outer, at(a, OuterBevel - 0.025f), at(a, OuterFace + 0.025f), r * 0.012f,
                   shade(colors::Metal, 1.1f + 0.2f * l));
    }
}

void GateView::buildSymbolRing()
{
    const float r = m_radius;
    const sf::Vector2f origin{0.f, 0.f};
    using geometry::TrackInner;
    using geometry::TrackOuter;

    appendRing(m_symbols, origin, TrackInner * r, TrackOuter * r, RingSegments, colors::Track);

    const float step = TwoPi / static_cast<float>(GlyphCount);
    const float glyphRadius = (TrackInner + TrackOuter) / 2.f * r;
    const float glyphSize = (TrackOuter - TrackInner) * 0.36f * r;

    for (int i = 0; i < GlyphCount; ++i) {
        const float a = static_cast<float>(i) * step;
        appendGlyph(m_symbols, i, polar(origin, a, glyphRadius), glyphSize, a,
                    r * geometry::GlyphStroke, colors::Glyph);

        // Divider between two glyphs.
        const float d = a + step / 2.f;
        appendLine(m_symbols, polar(origin, d, TrackInner * r + 2.f), polar(origin, d, TrackOuter * r - 2.f),
                   r * 0.005f, colors::TrackDivider);
    }
}

void GateView::buildInnerRim()
{
    const float r = m_radius;
    using geometry::HorizonRadius;
    using geometry::RimFace;
    using geometry::TrackInner;

    // Step up from the track: lit on the bottom-right.
    appendRing(m_rim, m_center, RimFace * r, TrackInner * r, RingSegments,
               [](float a, bool outer) {
                   const float l = lighting(a);
                   return shade(colors::MetalDark, outer ? 0.85f - 0.25f * l : 1.f - 0.1f * l);
               });
    // Rim face, then a dark lip around the event horizon.
    appendRing(m_rim, m_center, HorizonRadius * r + 3.f, RimFace * r, RingSegments,
               [](float a, bool) { return shade(colors::Metal, 0.95f + 0.15f * lighting(a)); });
    appendRing(m_rim, m_center, HorizonRadius * r, HorizonRadius * r + 3.f, RingSegments,
               shade(colors::MetalDark, 0.5f));
    // Empty centre: the back wall seen through the gate.
    appendDisc(m_rim, m_center, HorizonRadius * r, colors::Void, RingSegments);
}

void GateView::update(float /*dt*/)
{
}

void GateView::draw(sf::RenderTarget& target) const
{
    target.draw(m_outer);

    sf::RenderStates states;
    states.transform.translate(m_center).rotate(sf::degrees(m_ringAngle));
    target.draw(m_symbols, states);

    target.draw(m_rim);
}

} // namespace sgc::gate
