#include "gate/EventHorizon.hpp"

#include "gfx/Mesh.hpp"

#include <SFML/Graphics/RenderStates.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

namespace sgc::gate {

using namespace gfx;

namespace {

constexpr int Rings = 40;
constexpr int Segments = 120;

// Timeline of the opening burst (seconds).
constexpr float FlashEnd = 0.15f;
constexpr float BurstEnd = 1.05f;
constexpr float OpeningEnd = 2.2f;
constexpr float ClosingDuration = 1.f;

constexpr sf::Color Deep{5, 25, 85};
constexpr sf::Color Mid{45, 120, 220};
constexpr sf::Color Light{140, 210, 255};
constexpr sf::Color White{240, 250, 255};
constexpr sf::Color FlashColor{170, 215, 255};

float easeOut(float t)
{
    return 1.f - (1.f - t) * (1.f - t) * (1.f - t);
}

/// Brightness of the surface at normalised radius `r` and angle `a`.
float ripple(float r, float a, float t)
{
    const float x = r * std::cos(a);
    const float y = r * std::sin(a);
    // Angular terms fade towards the centre, where every angle meets: without
    // that, the centre shows a pinwheel of mismatched colours.
    const float w1 = std::sin(20.f * r - 2.4f * t + 0.9f * r * std::sin(2.f * a + 0.7f * t));
    const float w2 = std::sin(9.f * x + 1.6f * t) * std::sin(8.f * y - 1.2f * t);
    const float w3 = r * std::sin(5.f * a + 6.f * r - 0.9f * t);
    const float rim = std::pow(r, 6.f);
    const float core = (1.f - r) * (1.f - r) * (1.f - r);
    return 0.42f + 0.16f * w1 + 0.14f * w2 + 0.07f * w3 + 0.3f * rim + 0.25f * core;
}

/// Irregular edge of the burst, in [-1, 1].
float edgeNoise(float a, float t)
{
    return 0.5f * std::sin(5.f * a + 9.f * t) + 0.3f * std::sin(11.f * a - 13.f * t)
           + 0.2f * std::sin(19.f * a + 17.f * t);
}

sf::Color colorFor(float v)
{
    if (v <= 0.6f)
        return lerp(Deep, Mid, std::max(0.f, v) / 0.6f);
    if (v <= 1.f)
        return lerp(Mid, Light, (v - 0.6f) / 0.4f);
    return lerp(Light, White, (v - 1.f) / 0.6f);
}

} // namespace

void EventHorizon::setGeometry(sf::Vector2f center, float radius)
{
    m_center = center;
    m_radius = radius;
    rebuild();
}

void EventHorizon::open()
{
    if (m_state == State::Opening || m_state == State::Open)
        return;
    m_state = State::Opening;
    m_stateTime = 0.f;
}

void EventHorizon::close()
{
    if (m_state == State::Closed || m_state == State::Closing)
        return;
    m_state = State::Closing;
    m_stateTime = 0.f;
}

void EventHorizon::forceClose()
{
    m_state = State::Closed;
    m_stateTime = 0.f;
    rebuild();
}

EventHorizon::Shape EventHorizon::currentShape() const
{
    const float t = m_stateTime;
    Shape shape;
    switch (m_state) {
    case State::Closed:
    case State::Open:
        break;
    case State::Opening:
        if (t < FlashEnd) {
            const float s = t / FlashEnd;
            shape = {0.05f + 0.25f * s, 2.2f, 0.25f, s};
        } else if (t < BurstEnd) {
            // The unstable vortex surges out past the rim, then falls back.
            const float s = (t - FlashEnd) / (BurstEnd - FlashEnd);
            shape = {0.3f + 0.7f * easeOut(s) + 0.48f * std::sin(s * Pi), 2.f - 0.6f * s,
                     0.25f - 0.1f * s, std::max(0.f, 1.f - s * 2.5f)};
        } else {
            const float s = (t - BurstEnd) / (OpeningEnd - BurstEnd);
            shape = {1.f, 1.4f - 0.4f * easeOut(s), 0.15f * (1.f - s), 0.f};
        }
        break;
    case State::Closing: {
        const float s = std::min(t / ClosingDuration, 1.f);
        shape = {1.f - s * s, 1.f + 0.8f * s, 0.05f, s > 0.85f ? (1.f - s) / 0.15f * 0.6f : 0.f};
        break;
    }
    }
    return shape;
}

void EventHorizon::update(float dt)
{
    m_time += dt;
    m_stateTime += dt;

    if (m_state == State::Opening && m_stateTime >= OpeningEnd) {
        m_state = State::Open;
        m_stateTime = 0.f;
    } else if (m_state == State::Closing && m_stateTime >= ClosingDuration) {
        m_state = State::Closed;
        m_stateTime = 0.f;
    }
    rebuild();
}

void EventHorizon::rebuild()
{
    m_mesh.clear();
    m_flash.clear();
    if (m_state == State::Closed)
        return;

    const Shape shape = currentShape();
    const float radius = m_radius * shape.radiusScale;

    // Grid of positions and colours, then two triangles per cell.
    std::vector<sf::Vertex> grid(static_cast<std::size_t>((Rings + 1) * Segments));
    for (int i = 0; i <= Rings; ++i) {
        const float r = static_cast<float>(i) / static_cast<float>(Rings);
        for (int j = 0; j < Segments; ++j) {
            const float a = TwoPi * static_cast<float>(j) / static_cast<float>(Segments);
            const float distortion = 1.f + shape.turbulence * edgeNoise(a, m_time) * r * r * r;
            sf::Color color = colorFor(ripple(r, a, m_time) * shape.brightness);
            if (i == Rings)
                color.a = 200; // soft edge
            grid[static_cast<std::size_t>(i * Segments + j)] = {polar(m_center, a, r * radius * distortion),
                                                                 color};
        }
    }

    auto vertex = [&grid](int i, int j) {
        return grid[static_cast<std::size_t>(i * Segments + (j % Segments))];
    };
    for (int i = 0; i < Rings; ++i) {
        for (int j = 0; j < Segments; ++j) {
            m_mesh.append(vertex(i, j));
            m_mesh.append(vertex(i + 1, j));
            m_mesh.append(vertex(i + 1, j + 1));
            m_mesh.append(vertex(i, j));
            m_mesh.append(vertex(i + 1, j + 1));
            m_mesh.append(vertex(i, j + 1));
        }
    }

    if (shape.flash > 0.f)
        appendGlow(m_flash, m_center, m_radius * 1.9f, withAlpha(FlashColor, std::min(shape.flash, 1.f)), 48);
}

void EventHorizon::draw(sf::RenderTarget& target) const
{
    if (m_state == State::Closed)
        return;
    target.draw(m_mesh);
    target.draw(m_flash, sf::RenderStates(sf::BlendAdd));
}

} // namespace sgc::gate
