#pragma once

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/VertexArray.hpp>

namespace sgc::gate {

/// Procedural rendering of the gate: outer ring, rotating symbol ring and inner rim.
/// All dimensions derive from the outer radius given to setGeometry().
class GateView {
public:
    GateView();

    void setGeometry(sf::Vector2f center, float radius);
    [[nodiscard]] sf::Vector2f center() const { return m_center; }
    [[nodiscard]] float radius() const { return m_radius; }

    void update(float dt);
    void draw(sf::RenderTarget& target) const;

    /// Angle of the symbol ring in degrees, clockwise.
    [[nodiscard]] float ringAngle() const { return m_ringAngle; }

private:
    void rebuild();
    void buildOuterRing();
    void buildSymbolRing();
    void buildInnerRim();

    [[nodiscard]] sf::Vector2f at(float angle, float radial, float tangential = 0.f) const;

    sf::Vector2f m_center;
    float m_radius = 300.f;
    float m_ringAngle = 0.f;

    sf::VertexArray m_outer{sf::PrimitiveType::Triangles};
    sf::VertexArray m_symbols{sf::PrimitiveType::Triangles}; // centred on (0, 0), rotated at draw
    sf::VertexArray m_rim{sf::PrimitiveType::Triangles};
};

} // namespace sgc::gate
