#include "scenes/TelemetryPanel.hpp"

#include "gfx/Mesh.hpp"
#include "ui/Draw.hpp"
#include "ui/Theme.hpp"

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/VertexArray.hpp>

#include <cmath>
#include <cstdio>
#include <numbers>

namespace sgc {

namespace {
using Telemetry = control::Telemetry;

constexpr float GaugeHeight = 150.f;
constexpr float Gap = 12.f;
// Gauge arc: 240 degrees, symmetric around the top.
constexpr float ArcHalf = 2.f * std::numbers::pi_v<float> / 3.f;

constexpr sf::Color ChannelColors[] = {
    {90, 190, 255}, // energy
    {240, 160, 32}, // temperature
    {48, 208, 112}, // stability
};

sf::Color levelColor(int level, sf::Color normal)
{
    return level == 2 ? theme::Danger : level == 1 ? theme::Warning : normal;
}
} // namespace

TelemetryPanel::TelemetryPanel(const sf::Font& font, const Telemetry& telemetry)
    : m_font(font)
    , m_telemetry(telemetry)
    , m_panel(font, ui::utf8("TÉLÉMÉTRIE"))
{
}

void TelemetryPanel::setBounds(const sf::FloatRect& bounds)
{
    m_panel.setBounds(bounds);
}

void TelemetryPanel::drawGauge(sf::RenderTarget& target, Telemetry::Channel channel, sf::Vector2f center,
                               float radius) const
{
    const auto& info = Telemetry::info(channel);
    const float value = m_telemetry.value(channel);
    const float t = (value - info.min) / (info.max - info.min);
    const int level = m_telemetry.level(channel);
    const sf::Color color = levelColor(level, ChannelColors[channel]);
    const float thickness = radius * 0.16f;

    sf::VertexArray mesh(sf::PrimitiveType::Triangles);
    gfx::appendSector(mesh, center, radius - thickness, radius, -ArcHalf, ArcHalf, theme::FieldFill, 48);
    // Threshold marks of the warning and danger zones.
    const auto angleOf = [&](float v) { return -ArcHalf + 2.f * ArcHalf * (v - info.min) / (info.max - info.min); };
    const bool inverted = channel == Telemetry::Stability;
    const float warnEnd = inverted ? info.min : info.max;
    gfx::appendSector(mesh, center, radius + 2.f, radius + 5.f, std::min(angleOf(info.warning), angleOf(warnEnd)),
                      std::max(angleOf(info.warning), angleOf(warnEnd)), theme::Warning, 16);
    gfx::appendSector(mesh, center, radius + 2.f, radius + 5.f, std::min(angleOf(info.danger), angleOf(warnEnd)),
                      std::max(angleOf(info.danger), angleOf(warnEnd)), theme::Danger, 16);
    if (t > 0.002f)
        gfx::appendSector(mesh, center, radius - thickness, radius, -ArcHalf, -ArcHalf + 2.f * ArcHalf * t, color,
                          std::max(2, static_cast<int>(48 * t)));
    // Needle.
    const float needle = -ArcHalf + 2.f * ArcHalf * t;
    gfx::appendLine(mesh, gfx::polar(center, needle, radius * 0.25f), gfx::polar(center, needle, radius - thickness),
                    2.f, theme::Text);
    gfx::appendDisc(mesh, center, 4.f, theme::Text, 12);
    target.draw(mesh);

    char text[16];
    std::snprintf(text, sizeof text, "%.0f %s", static_cast<double>(value), info.unit);
    ui::drawText(target, m_font, ui::utf8(text), theme::FontNormal, {center.x, center.y + radius * 0.45f}, color,
                 ui::Align::Center);
    // The label doubles as the chart legend: underlined with the curve colour.
    const sf::Vector2f labelPos{center.x, center.y + radius * 0.9f};
    ui::drawText(target, m_font, ui::utf8(info.label), theme::FontSmall, labelPos, theme::TextDim, ui::Align::Center);
    sf::RectangleShape swatch({40.f, 3.f});
    swatch.setPosition({labelPos.x - 20.f, labelPos.y + 12.f});
    swatch.setFillColor(ChannelColors[channel]);
    target.draw(swatch);
}

void TelemetryPanel::drawChart(sf::RenderTarget& target, const sf::FloatRect& area) const
{
    sf::RectangleShape frame(area.size);
    frame.setPosition(area.position);
    frame.setFillColor(theme::FieldFill);
    frame.setOutlineColor(theme::FrameDim);
    frame.setOutlineThickness(1.f);
    target.draw(frame);

    // Grid: quarters vertically, 10 s steps horizontally.
    sf::VertexArray grid(sf::PrimitiveType::Lines);
    for (int i = 1; i < 4; ++i) {
        const float y = area.position.y + area.size.y * static_cast<float>(i) / 4.f;
        grid.append({{area.position.x, y}, theme::Grid});
        grid.append({{area.position.x + area.size.x, y}, theme::Grid});
    }
    for (int i = 1; i < 6; ++i) {
        const float x = area.position.x + area.size.x * static_cast<float>(i) / 6.f;
        grid.append({{x, area.position.y}, theme::Grid});
        grid.append({{x, area.position.y + area.size.y}, theme::Grid});
    }
    target.draw(grid);

    // Curves, normalised to each channel's range; newest sample on the right.
    for (int c = 0; c < Telemetry::ChannelCount; ++c) {
        const auto channel = static_cast<Telemetry::Channel>(c);
        const auto& info = Telemetry::info(channel);
        const auto samples = m_telemetry.history(channel);
        if (samples.size() < 2)
            continue;
        sf::VertexArray curve(sf::PrimitiveType::Triangles);
        const float step = area.size.x / static_cast<float>(Telemetry::HistorySize - 1);
        const float x0 = area.position.x + area.size.x - step * static_cast<float>(samples.size() - 1);
        const auto point = [&](std::size_t i) {
            const float t = (samples[i] - info.min) / (info.max - info.min);
            return sf::Vector2f{x0 + step * static_cast<float>(i), area.position.y + area.size.y * (1.f - t)};
        };
        for (std::size_t i = 1; i < samples.size(); ++i)
            gfx::appendLine(curve, point(i - 1), point(i), 2.f, ChannelColors[c]);
        target.draw(curve);
    }

    ui::drawText(target, m_font, "-60 s", theme::FontSmall, {area.position.x + 4.f, area.position.y + area.size.y + 12.f},
                 theme::TextDim);
    ui::drawText(target, m_font, ui::utf8("maintenant"), theme::FontSmall,
                 {area.position.x + area.size.x, area.position.y + area.size.y + 12.f}, theme::TextDim,
                 ui::Align::Right);
}

void TelemetryPanel::draw(sf::RenderTarget& target) const
{
    m_panel.draw(target);
    const auto area = m_panel.contentArea();

    const float radius = std::min(area.size.x / 6.f - 10.f, GaugeHeight * 0.48f);
    for (int c = 0; c < Telemetry::ChannelCount; ++c) {
        const float cx = area.position.x + area.size.x * (static_cast<float>(c) * 2.f + 1.f) / 6.f;
        drawGauge(target, static_cast<Telemetry::Channel>(c), {cx, area.position.y + radius + 8.f}, radius);
    }

    const float chartTop = area.position.y + GaugeHeight + Gap;
    drawChart(target, {{area.position.x, chartTop},
                       {area.size.x, area.position.y + area.size.y - chartTop - 26.f}});
}

} // namespace sgc
