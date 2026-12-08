#include "scenes/GateDemo.hpp"

#include "gate/Glyphs.hpp"

#include <algorithm>
#include <numeric>

namespace sgc {

namespace {
constexpr int AddressLength = 7;
constexpr float PauseBetweenChevrons = 0.35f;
} // namespace

GateDemo::GateDemo(gate::GateView& gate)
    : m_gate(gate)
{
}

void GateDemo::start()
{
    reset();

    // Six distinct destination glyphs, then the point of origin.
    std::vector<int> pool(gate::GlyphCount - 1);
    std::iota(pool.begin(), pool.end(), 1);
    std::shuffle(pool.begin(), pool.end(), m_random);
    m_address.assign(pool.begin(), pool.begin() + (AddressLength - 1));
    m_address.push_back(gate::PointOfOrigin);

    m_index = 0;
    m_phase = Phase::Rotate;
    message("Démonstration : numérotation d'une adresse aléatoire");
}

void GateDemo::reset()
{
    m_phase = Phase::Idle;
    m_gate.stopRotation();
    m_gate.resetChevrons();
    m_gate.horizon().forceClose();
}

void GateDemo::message(const std::string& text)
{
    if (m_onMessage)
        m_onMessage(text);
}

void GateDemo::update(float dt)
{
    switch (m_phase) {
    case Phase::Idle:
        break;

    case Phase::Rotate: {
        // The ring alternates its direction for each symbol.
        const auto direction = m_index % 2 == 0 ? gate::GateView::Direction::CounterClockwise
                                                : gate::GateView::Direction::Clockwise;
        m_gate.rotateToGlyph(m_address[m_index], direction);
        m_phase = Phase::Rotating;
        break;
    }

    case Phase::Rotating:
        if (!m_gate.isRotating()) {
            const int length = static_cast<int>(m_address.size());
            m_gate.engageChevron(gate::GateView::chevronSlot(static_cast<int>(m_index), length));
            message("Chevron " + std::to_string(m_index + 1) + " enclenché : "
                    + std::string(gate::glyphName(m_address[m_index])));
            m_phase = Phase::Engaging;
        }
        break;

    case Phase::Engaging:
        if (!m_gate.isEngaging()) {
            m_timer = PauseBetweenChevrons;
            m_phase = Phase::Pause;
        }
        break;

    case Phase::Pause:
        m_timer -= dt;
        if (m_timer > 0.f)
            break;
        if (++m_index < m_address.size()) {
            m_phase = Phase::Rotate;
        } else {
            m_gate.horizon().open();
            message("Chevron 7 verrouillé. Vortex établi !");
            m_phase = Phase::Opening;
        }
        break;

    case Phase::Opening:
        if (m_gate.horizon().state() == gate::EventHorizon::State::Open)
            m_phase = Phase::Idle;
        break;
    }
}

} // namespace sgc
