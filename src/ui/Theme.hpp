#pragma once

#include <SFML/Graphics/Color.hpp>

/// Central colour palette and metrics of the "SGC console" look.
namespace sgc::theme {

// Backgrounds
inline constexpr sf::Color Letterbox{0, 0, 0};
inline constexpr sf::Color Background{5, 8, 15};
inline constexpr sf::Color Grid{14, 26, 44};
inline constexpr sf::Color Panel{9, 17, 30, 235};
inline constexpr sf::Color PanelHeader{16, 38, 66};

// Lines and frames
inline constexpr sf::Color Frame{31, 111, 178};
inline constexpr sf::Color FrameDim{22, 60, 98};
inline constexpr sf::Color FrameFocus{90, 190, 255};

// Text
inline constexpr sf::Color Text{205, 230, 255};
inline constexpr sf::Color TextDim{110, 140, 170};
inline constexpr sf::Color TextDisabled{60, 80, 100};

// Accents and states
inline constexpr sf::Color Accent{240, 160, 32};      // amber, chevrons and highlights
inline constexpr sf::Color AccentDim{120, 78, 14};
inline constexpr sf::Color Ok{48, 208, 112};
inline constexpr sf::Color Warning{240, 200, 40};
inline constexpr sf::Color Danger{224, 48, 48};
inline constexpr sf::Color DangerDim{90, 20, 20};

// Widgets
inline constexpr sf::Color ButtonFill{14, 32, 56};
inline constexpr sf::Color ButtonHover{22, 52, 88};
inline constexpr sf::Color ButtonPressed{36, 82, 130};
inline constexpr sf::Color Selection{40, 90, 140};
inline constexpr sf::Color Hover{20, 44, 74};
inline constexpr sf::Color FieldFill{4, 10, 20};

// Font sizes
inline constexpr unsigned FontSmall = 16;
inline constexpr unsigned FontNormal = 20;
inline constexpr unsigned FontLarge = 26;
inline constexpr unsigned FontTitle = 34;

// Metrics
inline constexpr float Chamfer = 10.f;
inline constexpr float FrameThickness = 2.f;
inline constexpr float HeaderHeight = 32.f;
inline constexpr float Padding = 12.f;

} // namespace sgc::theme
