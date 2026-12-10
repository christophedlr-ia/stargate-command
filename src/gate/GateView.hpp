#pragma once

#include "gate/EventHorizon.hpp"
#include "gate/Iris.hpp"

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/VertexArray.hpp>

#include <array>

namespace sgc::gate {

/// Procedural rendering of the gate: outer ring, rotating symbol ring and inner rim.
/// All dimensions derive from the outer radius given to setGeometry().
class GateView {
public:
    enum class ChevronState { Off, Engaging, Locked };
    enum class Direction { Clockwise, CounterClockwise };

    /// Chevron slots are numbered clockwise from the top one (slot 0, the master chevron).
    static constexpr int ChevronCount = 9;

    GateView();

    void setGeometry(sf::Vector2f center, float radius);
    [[nodiscard]] sf::Vector2f center() const { return m_center; }
    [[nodiscard]] float radius() const { return m_radius; }

    void update(float dt);
    void draw(sf::RenderTarget& target) const;

    /// Angle of the symbol ring in degrees, clockwise.
    [[nodiscard]] float ringAngle() const { return m_ringAngle; }

    // --- Symbol ring ------------------------------------------------------------
    /// Turns the symbol ring until `glyph` sits under the master chevron, with an
    /// acceleration and a deceleration. Does nothing if it is already there.
    void rotateToGlyph(int glyph, Direction direction);
    /// Turns the ring by a number of glyph positions (positive: clockwise).
    void rotateBy(int glyphs);
    void stopRotation();
    /// Slows the ring down (1: normal speed).
    void setRotationSpeed(float speed) { m_rotationSpeed = speed; }
    [[nodiscard]] bool isRotating() const { return m_rotating; }
    /// Glyph currently closest to the master chevron.
    [[nodiscard]] int glyphAtTop() const;

    // --- Chevrons -------------------------------------------------------------
    /// Slot lit for the `symbolIndex`-th symbol (0-based) of an address of
    /// `addressLength` symbols: the last one always locks the master chevron.
    [[nodiscard]] static int chevronSlot(int symbolIndex, int addressLength);

    /// Plays the engage sequence: the master chevron moves and lights, then the
    /// chevron of `slot` locks. Engaging slot 0 locks the master itself.
    void engageChevron(int slot);
    /// Engages the master chevron without locking anything (failed lock).
    void engageMaster() { m_masterTime = 0.f; }
    void setChevronLocked(int slot, bool locked);
    void resetChevrons();
    [[nodiscard]] ChevronState chevronState(int slot) const;
    /// True while an engage sequence is playing.
    [[nodiscard]] bool isEngaging() const { return m_masterTime >= 0.f; }

    // --- Event horizon ----------------------------------------------------------
    [[nodiscard]] EventHorizon& horizon() { return m_horizon; }
    [[nodiscard]] const EventHorizon& horizon() const { return m_horizon; }
    [[nodiscard]] Iris& iris() { return m_iris; }
    [[nodiscard]] const Iris& iris() const { return m_iris; }

private:
    struct Chevron {
        ChevronState state = ChevronState::Off;
        float time = 0.f; // time since the engage sequence started
    };

    void rebuild();
    void buildOuterRing();
    void buildSymbolRing();
    void buildInnerRim();
    void buildChevronHousings();
    void buildLamps();
    [[nodiscard]] float lampLight(int slot) const;
    void startRotation(float deltaDegrees);

    [[nodiscard]] sf::Vector2f at(float angle, float radial, float tangential = 0.f) const;

    sf::Vector2f m_center;
    float m_radius = 300.f;
    float m_ringAngle = 0.f;

    bool m_rotating = false;
    float m_rotationFrom = 0.f;
    float m_rotationDelta = 0.f;
    float m_rotationTime = 0.f;
    float m_rotationDuration = 0.f;
    float m_rotationSpeed = 1.f;

    sf::VertexArray m_outer{sf::PrimitiveType::Triangles};
    sf::VertexArray m_symbols{sf::PrimitiveType::Triangles}; // centred on (0, 0), rotated at draw
    sf::VertexArray m_rim{sf::PrimitiveType::Triangles};
    sf::VertexArray m_lamps{sf::PrimitiveType::Triangles};
    sf::VertexArray m_glows{sf::PrimitiveType::Triangles}; // drawn with additive blending

    EventHorizon m_horizon;
    Iris m_iris;
    std::array<Chevron, ChevronCount> m_chevrons{};
    float m_masterTime = -1.f; // < 0 when the master chevron is at rest
};

} // namespace sgc::gate
