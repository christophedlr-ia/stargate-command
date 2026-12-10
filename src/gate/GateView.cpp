#include "gate/GateView.hpp"

#include "gate/GateTheme.hpp"
#include "gate/Glyphs.hpp"
#include "gfx/Mesh.hpp"

#include <SFML/Graphics/RenderStates.hpp>

#include <algorithm>
#include <cassert>
#include <cmath>

namespace sgc::gate {

using namespace gfx;

namespace {

constexpr int RingSegments = 180;
constexpr float SlotStep = 40.f; // degrees between two chevrons

/// Light comes from the top-left: returns -1 (in shadow) .. 1 (facing the light).
float lighting(float angle)
{
    return std::cos(angle - toRadians(-45.f));
}

constexpr float GlyphStep = 360.f / static_cast<float>(GlyphCount);

/// Wraps an angle in degrees to [0, 360).
float wrap(float degrees)
{
    degrees = std::fmod(degrees, 360.f);
    return degrees < 0.f ? degrees + 360.f : degrees;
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
    m_horizon.setGeometry(center, geometry::HorizonRadius * radius);
    // Slightly wider than the horizon so its rippling edge stays hidden.
    m_iris.setGeometry(center, geometry::IrisRadius * radius);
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
    buildChevronHousings();
    buildLamps();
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

void GateView::buildChevronHousings()
{
    for (int slot = 0; slot < ChevronCount; ++slot) {
        const float a = toRadians(static_cast<float>(slot) * SlotStep);
        const float l = lighting(a);
        const sf::Color base = shade(colors::Housing, 1.f + 0.25f * l);

        // Main body: a trapezoid narrowing towards the centre, with a darker outline.
        appendQuad(m_outer, at(a, 1.08f, -0.112f), at(a, 1.08f, 0.112f), at(a, 0.87f, 0.056f),
                   at(a, 0.87f, -0.056f), shade(base, 0.55f));
        appendQuad(m_outer, at(a, 1.07f, -0.1f), at(a, 1.07f, 0.1f), at(a, 0.88f, 0.048f),
                   at(a, 0.88f, -0.048f), base);
        // Recess holding the lamp.
        appendQuad(m_outer, at(a, 1.05f, -0.083f), at(a, 1.05f, 0.083f), at(a, 0.89f, 0.012f),
                   at(a, 0.89f, -0.012f), shade(colors::MetalDark, 0.6f));
        // Side bevels: lit edge and shadowed edge.
        appendLine(m_outer, at(a, 1.07f, -0.1f), at(a, 0.88f, -0.048f), m_radius * 0.006f,
                   shade(base, 1.25f));
        appendLine(m_outer, at(a, 1.07f, 0.1f), at(a, 0.88f, 0.048f), m_radius * 0.006f,
                   shade(base, 0.7f));
    }
}

void GateView::rotateToGlyph(int glyph, Direction direction)
{
    assert(glyph >= 0 && glyph < GlyphCount);
    // Glyph i sits at i * step on the ring: it is at the top when the ring angle is -i * step.
    const float target = -static_cast<float>(glyph) * GlyphStep;
    float delta = wrap(target - m_ringAngle);
    if (delta > 359.9f)
        delta = 0.f;
    if (direction == Direction::CounterClockwise && delta > 0.f)
        delta -= 360.f;
    startRotation(delta);
}

void GateView::rotateBy(int glyphs)
{
    startRotation(static_cast<float>(glyphs) * GlyphStep);
}

void GateView::startRotation(float deltaDegrees)
{
    if (std::abs(deltaDegrees) < 0.01f) {
        m_rotating = false;
        return;
    }
    m_rotating = true;
    m_rotationFrom = m_ringAngle;
    m_rotationDelta = deltaDegrees;
    m_rotationTime = 0.f;
    m_rotationDuration = geometry::RotationBaseTime
                         + std::abs(deltaDegrees) / geometry::RotationDegreesPerSecond;
}

void GateView::stopRotation()
{
    m_rotating = false;
}

int GateView::glyphAtTop() const
{
    const int index = static_cast<int>(std::lround(wrap(-m_ringAngle) / GlyphStep));
    return index % GlyphCount;
}

int GateView::chevronSlot(int symbolIndex, int addressLength)
{
    // Order in which the chevrons light: right side, left side, then the bottom pair.
    static constexpr std::array<int, 8> Order{1, 2, 3, 6, 7, 8, 4, 5};
    assert(addressLength >= 2 && addressLength <= 9);
    assert(symbolIndex >= 0 && symbolIndex < addressLength);
    if (symbolIndex == addressLength - 1)
        return 0;
    return Order[static_cast<std::size_t>(symbolIndex)];
}

void GateView::engageChevron(int slot)
{
    assert(slot >= 0 && slot < ChevronCount);
    auto& chevron = m_chevrons[static_cast<std::size_t>(slot)];
    if (chevron.state == ChevronState::Off) {
        chevron.state = ChevronState::Engaging;
        chevron.time = 0.f;
    }
    m_masterTime = 0.f;
}

void GateView::setChevronLocked(int slot, bool locked)
{
    assert(slot >= 0 && slot < ChevronCount);
    m_chevrons[static_cast<std::size_t>(slot)] = {locked ? ChevronState::Locked : ChevronState::Off, 0.f};
}

void GateView::resetChevrons()
{
    m_chevrons.fill({});
    m_masterTime = -1.f;
}

GateView::ChevronState GateView::chevronState(int slot) const
{
    assert(slot >= 0 && slot < ChevronCount);
    return m_chevrons[static_cast<std::size_t>(slot)].state;
}

float GateView::lampLight(int slot) const
{
    const auto& chevron = m_chevrons[static_cast<std::size_t>(slot)];
    float light = 0.f;
    if (chevron.state == ChevronState::Locked)
        light = 1.f;
    else if (chevron.state == ChevronState::Engaging)
        light = std::clamp((chevron.time / geometry::EngageDuration - 0.35f) / 0.2f, 0.f, 1.f);

    // The master chevron lights while it is engaged, whatever slot is locking.
    if (slot == 0 && m_masterTime >= 0.f) {
        const float p = m_masterTime / geometry::EngageDuration;
        light = std::max(light, std::clamp(std::sin(p * Pi) * 1.6f, 0.f, 1.f));
    }
    return light;
}

void GateView::buildLamps()
{
    m_lamps.clear();
    m_glows.clear();

    // The glyph under the master chevron glows while it is being encoded.
    if (m_masterTime >= 0.f) {
        const float strength = std::sin(m_masterTime / geometry::EngageDuration * Pi);
        const int glyph = glyphAtTop();
        const float a = toRadians(static_cast<float>(glyph) * GlyphStep + m_ringAngle);
        const float glyphRadius = (geometry::TrackInner + geometry::TrackOuter) / 2.f * m_radius;
        const float glyphSize = (geometry::TrackOuter - geometry::TrackInner) * 0.36f * m_radius;
        const sf::Vector2f position = polar(m_center, a, glyphRadius);
        appendGlow(m_glows, position, glyphSize * 1.6f, withAlpha(colors::LampGlow, 0.5f * strength));
        appendGlyph(m_lamps, glyph, position, glyphSize, a, m_radius * geometry::GlyphStroke,
                    lerp(colors::Glyph, colors::GlyphActive, strength));
    }

    for (int slot = 0; slot < ChevronCount; ++slot) {
        const float a = toRadians(static_cast<float>(slot) * SlotStep);
        const float light = lampLight(slot);

        // The master chevron slides towards the centre while engaging.
        float o = 0.f;
        if (slot == 0 && m_masterTime >= 0.f)
            o = 0.035f * std::sin(m_masterTime / geometry::EngageDuration * Pi);

        const sf::Color color = lerp(colors::LampOff, colors::LampOn, light);
        const sf::Vector2f A = at(a, 1.04f - o, -0.075f);
        const sf::Vector2f B = at(a, 0.9f - o, 0.f);
        const sf::Vector2f C = at(a, 1.04f - o, 0.075f);
        const sf::Vector2f D = at(a, 1.04f - o, 0.035f);
        const sf::Vector2f E = at(a, 0.945f - o, 0.f);
        const sf::Vector2f F = at(a, 1.04f - o, -0.035f);
        appendQuad(m_lamps, A, B, E, F, color);
        appendQuad(m_lamps, B, C, D, E, color);

        if (light > 0.f) {
            // Hot core along the V, then a wide halo.
            const sf::Color core = withAlpha(colors::LampCore, light);
            appendLine(m_lamps, at(a, 1.025f - o, -0.055f), at(a, 0.925f - o, 0.f), m_radius * 0.008f, core);
            appendLine(m_lamps, at(a, 0.925f - o, 0.f), at(a, 1.025f - o, 0.055f), m_radius * 0.008f, core);
            appendGlow(m_glows, at(a, 0.98f - o, 0.f), m_radius * 0.16f,
                       withAlpha(colors::LampGlow, light * 0.75f));
        }
    }
}

void GateView::update(float dt)
{
    if (m_rotating) {
        m_rotationTime = std::min(m_rotationTime + dt * m_rotationSpeed, m_rotationDuration);
        const float p = m_rotationTime / m_rotationDuration;
        const float eased = 0.5f - 0.5f * std::cos(p * Pi); // accelerate, then decelerate
        m_ringAngle = m_rotationFrom + m_rotationDelta * eased;
        if (m_rotationTime >= m_rotationDuration) {
            m_ringAngle = wrap(m_rotationFrom + m_rotationDelta);
            m_rotating = false;
        }
    }

    for (auto& chevron : m_chevrons) {
        if (chevron.state != ChevronState::Engaging)
            continue;
        chevron.time += dt;
        if (chevron.time >= geometry::EngageDuration)
            chevron = {ChevronState::Locked, 0.f};
    }
    if (m_masterTime >= 0.f) {
        m_masterTime += dt;
        if (m_masterTime >= geometry::EngageDuration)
            m_masterTime = -1.f;
    }
    m_horizon.update(dt);
    m_iris.update(dt);
    buildLamps();
}

void GateView::draw(sf::RenderTarget& target) const
{
    target.draw(m_outer);

    sf::RenderStates states;
    states.transform.translate(m_center).rotate(sf::degrees(m_ringAngle));
    target.draw(m_symbols, states);

    target.draw(m_rim);
    m_horizon.draw(target);
    m_iris.draw(target);
    target.draw(m_lamps);
    target.draw(m_glows, sf::RenderStates(sf::BlendAdd));
}

} // namespace sgc::gate
