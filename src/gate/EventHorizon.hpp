#pragma once

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/VertexArray.hpp>

namespace sgc::gate {

/// Animated event horizon: the unstable vortex burst when the wormhole opens,
/// a rippling surface while it is established, and the collapse on shutdown.
/// Drawn as a polar mesh whose vertex colours are recomputed every frame.
class EventHorizon {
public:
    enum class State { Closed, Opening, Open, Closing };

    void setGeometry(sf::Vector2f center, float radius);

    void open();
    void close();
    /// Removes the horizon immediately, without the collapse animation.
    void forceClose();

    [[nodiscard]] State state() const { return m_state; }
    [[nodiscard]] bool isActive() const { return m_state != State::Closed; }

    void update(float dt);
    void draw(sf::RenderTarget& target) const;

private:
    struct Shape {
        float radiusScale = 1.f; // relative to the rim radius (> 1 during the burst)
        float brightness = 1.f;
        float turbulence = 0.f;  // edge distortion
        float flash = 0.f;       // additive flash over the whole gate
    };

    [[nodiscard]] Shape currentShape() const;
    void rebuild();

    sf::Vector2f m_center;
    float m_radius = 200.f;

    State m_state = State::Closed;
    float m_stateTime = 0.f; // time in the current state
    float m_time = 0.f;      // free-running clock for the ripples

    sf::VertexArray m_mesh{sf::PrimitiveType::Triangles};
    sf::VertexArray m_flash{sf::PrimitiveType::Triangles};
};

} // namespace sgc::gate
