#include "gate/Iris.hpp"

#include "gate/GateTheme.hpp"
#include "gfx/Mesh.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace sgc::gate {

namespace {
constexpr int BladeCount = 20;
constexpr int BladeSteps = 10;
constexpr sf::Color Titanium{150, 156, 166};
constexpr sf::Color TitaniumDark{70, 76, 88};
constexpr sf::Color BladeEdge{28, 32, 40};
} // namespace

void Iris::setGeometry(sf::Vector2f center, float radius)
{
    m_center = center;
    m_radius = radius;
    rebuild();
}

void Iris::crank(bool close)
{
    close ? this->close() : open();
    m_cranked = true;
}

void Iris::close()
{
    m_cranked = false;
    if (m_state == State::Open || m_state == State::Opening)
        m_state = State::Closing;
}

void Iris::open()
{
    m_cranked = false;
    if (m_state == State::Closed || m_state == State::Closing)
        m_state = State::Opening;
}

void Iris::update(float dt)
{
    if (!m_powered && !m_cranked)
        return;
    const float step = dt / (m_cranked ? CrankDuration : MoveDuration);
    if (m_state == State::Closing) {
        m_closure = std::min(1.f, m_closure + step);
        if (m_closure >= 1.f)
            m_state = State::Closed;
        rebuild();
    } else if (m_state == State::Opening) {
        m_closure = std::max(0.f, m_closure - step);
        if (m_closure <= 0.f)
            m_state = State::Open;
        rebuild();
    }
}

void Iris::rebuild()
{
    m_mesh.clear();
    if (m_closure <= 0.f)
        return;

    // Smooth motion; the aperture shrinks from the rim to the centre.
    const float t = m_closure * m_closure * (3.f - 2.f * m_closure);
    const float aperture = m_radius * (1.f - t);
    constexpr float pi = std::numbers::pi_v<float>;
    const float pitch = 2.f * pi / BladeCount;
    const float span = pitch * 1.9f;      // blades overlap their neighbours
    const float twist = pitch * 3.f * t;  // blades curve as they slide in

    for (int blade = 0; blade < BladeCount; ++blade) {
        const float start = static_cast<float>(blade) * pitch + (1.f - t) * pitch * 2.f;
        const sf::Color base = gfx::lerp(Titanium, TitaniumDark, (blade % 2 == 0) ? 0.15f : 0.35f);
        for (int k = 0; k < BladeSteps; ++k) {
            auto point = [&](int i, bool leading) {
                const float u = static_cast<float>(i) / BladeSteps;
                const float r = m_radius - (m_radius - aperture) * u;
                const float a = start + twist * u + (leading ? span * (1.f - 0.6f * u) : 0.f);
                return gfx::polar(m_center, a, r);
            };
            const float u = static_cast<float>(k) / BladeSteps;
            const sf::Color color = gfx::shade(base, 1.05f - 0.35f * u);
            gfx::appendQuad(m_mesh, point(k, false), point(k, true), point(k + 1, true), point(k + 1, false), color);
            gfx::appendLine(m_mesh, point(k, false), point(k + 1, false), 1.6f, BladeEdge);
        }
    }
    // Hub that hides the meeting point of the blades once closed.
    if (t > 0.9f)
        gfx::appendDisc(m_mesh, m_center, m_radius * 0.06f * (t - 0.9f) * 10.f, TitaniumDark, 20);
    gfx::appendRing(m_mesh, m_center, m_radius * 0.985f, m_radius, 96, colors::MetalDark);
}

void Iris::draw(sf::RenderTarget& target) const
{
    target.draw(m_mesh);
}

} // namespace sgc::gate
