#pragma once

#include <SFML/Graphics/Color.hpp>

/// Colours and proportions of the gate. Radii are fractions of the outer radius.
namespace sgc::gate {

namespace colors {
inline constexpr sf::Color Metal{92, 100, 114};
inline constexpr sf::Color MetalDark{52, 58, 70};
inline constexpr sf::Color Track{30, 34, 44};
inline constexpr sf::Color TrackDivider{58, 64, 78};
inline constexpr sf::Color Glyph{196, 202, 214};
inline constexpr sf::Color Void{3, 5, 10};
inline constexpr sf::Color Housing{120, 112, 100};
inline constexpr sf::Color LampOff{78, 36, 12};
inline constexpr sf::Color LampOn{255, 150, 40};
inline constexpr sf::Color LampCore{255, 230, 170};
inline constexpr sf::Color LampGlow{255, 120, 20, 190};
inline constexpr sf::Color GlyphActive{255, 170, 60};
} // namespace colors

namespace geometry {
inline constexpr float OuterRadius = 1.f;
inline constexpr float OuterBevel = 0.965f;
inline constexpr float OuterFace = 0.885f;
inline constexpr float TrackOuter = 0.86f;
inline constexpr float TrackInner = 0.695f;
inline constexpr float RimFace = 0.675f;
inline constexpr float HorizonRadius = 0.635f;
inline constexpr float IrisRadius = 0.662f;
inline constexpr float GlyphStroke = 0.0085f;
/// Duration of a chevron engage sequence, in seconds.
inline constexpr float EngageDuration = 0.9f;
/// Rotation timing: fixed part plus time per degree travelled.
inline constexpr float RotationBaseTime = 0.5f;
inline constexpr float RotationDegreesPerSecond = 110.f;
/// Extent of the chevrons beyond the outer ring, for layout.
inline constexpr float ChevronExtent = 1.08f;
} // namespace geometry

} // namespace sgc::gate
