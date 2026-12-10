#pragma once

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/VertexArray.hpp>

namespace sgc::gate {

/// Titanium iris drawn over the event horizon: 20 overlapping blades that
/// slide from the rim to the centre.
class Iris {
public:
    enum class State { Open, Closing, Closed, Opening };

    static constexpr float MoveDuration = 1.4f;
    static constexpr float CrankDuration = 10.f; // by hand

    void setGeometry(sf::Vector2f center, float radius);

    void close();
    void open();
    void toggle() { isClosedOrClosing() ? open() : close(); }

    /// Without power the iris freezes where it is, unless cranked by hand.
    void setPowered(bool powered) { m_powered = powered; }
    /// Moves the iris slowly by hand, with or without power.
    void crank(bool close);

    [[nodiscard]] State state() const { return m_state; }
    /// True only when fully closed: nothing can pass.
    [[nodiscard]] bool isClosed() const { return m_state == State::Closed; }
    [[nodiscard]] bool isClosedOrClosing() const { return m_state == State::Closed || m_state == State::Closing; }

    void update(float dt);
    void draw(sf::RenderTarget& target) const;

private:
    void rebuild();

    sf::Vector2f m_center;
    float m_radius = 200.f;
    State m_state = State::Open;
    bool m_powered = true;
    bool m_cranked = false;
    float m_closure = 0.f; // 0 open, 1 closed
    sf::VertexArray m_mesh{sf::PrimitiveType::Triangles};
};

} // namespace sgc::gate
