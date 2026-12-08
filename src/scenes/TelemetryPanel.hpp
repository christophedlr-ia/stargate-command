#pragma once

#include "control/Telemetry.hpp"
#include "ui/Panel.hpp"

namespace sgc {

/// Side panel of the telemetry: one arc gauge per channel and their curves
/// over the last minute.
class TelemetryPanel {
public:
    TelemetryPanel(const sf::Font& font, const control::Telemetry& telemetry);

    void setBounds(const sf::FloatRect& bounds);
    void draw(sf::RenderTarget& target) const;

private:
    void drawGauge(sf::RenderTarget& target, control::Telemetry::Channel channel, sf::Vector2f center,
                   float radius) const;
    void drawChart(sf::RenderTarget& target, const sf::FloatRect& area) const;

    const sf::Font& m_font;
    const control::Telemetry& m_telemetry;
    ui::Panel m_panel;
};

} // namespace sgc
