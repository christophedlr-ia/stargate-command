#include "scenes/PowerPanel.hpp"

#include "ui/Draw.hpp"
#include "ui/Theme.hpp"

#include <SFML/Graphics/RectangleShape.hpp>

#include <algorithm>
#include <cmath>
#include <string>

namespace sgc {

namespace {
using Incident = control::PowerSystem::Incident;
using Generator = control::PowerSystem::Generator;

constexpr float StatusHeight = 40.f;
constexpr float RowHeight = 50.f;
constexpr float LabelWidth = 170.f;
constexpr float ValueWidth = 130.f;
constexpr float BarHeight = 18.f;
constexpr float ButtonHeight = 44.f;
constexpr float Gap = 12.f;

std::string percent(float value)
{
    return std::to_string(static_cast<int>(std::lround(value))) + " %";
}
} // namespace

PowerPanel::PowerPanel(const sf::Font& font, control::PowerSystem& power)
    : m_font(font)
    , m_power(power)
    , m_panel(font, ui::utf8("ÉNERGIE"))
    , m_generatorButton(font, ui::utf8("DÉMARRER GÉNÉRATEUR"), ui::Button::Style::Accent)
    , m_breakerButton(font, ui::utf8("RÉARMER DISJONCTEUR"), ui::Button::Style::Danger)
    , m_crankCloseButton(font, ui::utf8("FERMER IRIS (MANUEL)"))
    , m_crankOpenButton(font, ui::utf8("OUVRIR IRIS (MANUEL)"))
{
    m_generatorButton.setOnClick([this] { m_power.toggleGenerator(); });
    m_breakerButton.setOnClick([this] { m_power.resetBreaker(); });
    m_crankCloseButton.setOnClick([this] {
        if (m_onCrank)
            m_onCrank(true);
    });
    m_crankOpenButton.setOnClick([this] {
        if (m_onCrank)
            m_onCrank(false);
    });
}

void PowerPanel::setBounds(const sf::FloatRect& bounds)
{
    m_panel.setBounds(bounds);
    const auto area = m_panel.contentArea();
    const float width = (area.size.x - Gap) / 2.f;
    const float right = area.position.x + width + Gap;
    const float bottom = area.position.y + area.size.y - ButtonHeight;
    const float top = bottom - ButtonHeight - Gap;
    m_generatorButton.setBounds({{area.position.x, top}, {width, ButtonHeight}});
    m_breakerButton.setBounds({{right, top}, {width, ButtonHeight}});
    m_crankCloseButton.setBounds({{area.position.x, bottom}, {width, ButtonHeight}});
    m_crankOpenButton.setBounds({{right, bottom}, {width, ButtonHeight}});
}

void PowerPanel::handleEvent(const sf::Event& event)
{
    m_generatorButton.handleEvent(event);
    m_breakerButton.handleEvent(event);
    m_crankCloseButton.handleEvent(event);
    m_crankOpenButton.handleEvent(event);
}

void PowerPanel::update(float dt)
{
    m_generatorButton.setLabel(
        ui::utf8(m_power.generator() == Generator::Off ? "DÉMARRER GÉNÉRATEUR" : "ARRÊTER GÉNÉRATEUR"));
    m_breakerButton.setEnabled(m_power.incident() == Incident::Overload);
    m_crankCloseButton.setEnabled(!m_power.hasMainPower());
    m_crankOpenButton.setEnabled(!m_power.hasMainPower());
    m_generatorButton.update(dt);
    m_breakerButton.update(dt);
    m_crankCloseButton.update(dt);
    m_crankOpenButton.update(dt);
}

void PowerPanel::drawBar(sf::RenderTarget& target, int row, const char* label, float fraction,
                         const std::string& value, sf::Color color) const
{
    const auto area = m_panel.contentArea();
    const float mid = area.position.y + StatusHeight + RowHeight * (static_cast<float>(row) + 0.5f);
    ui::drawText(target, m_font, ui::utf8(label), theme::FontNormal, {area.position.x, mid}, theme::Text);

    const float width = area.size.x - LabelWidth - ValueWidth;
    sf::RectangleShape track({width, BarHeight});
    track.setPosition({area.position.x + LabelWidth, mid - BarHeight / 2.f});
    track.setFillColor(theme::FieldFill);
    track.setOutlineColor(theme::FrameDim);
    track.setOutlineThickness(1.f);
    target.draw(track);

    sf::RectangleShape bar({width * std::clamp(fraction, 0.f, 1.f), BarHeight});
    bar.setPosition(track.getPosition());
    bar.setFillColor(color);
    target.draw(bar);

    ui::drawText(target, m_font, ui::utf8(value), theme::FontNormal, {area.position.x + area.size.x, mid}, color,
                 ui::Align::Right);
}

void PowerPanel::draw(sf::RenderTarget& target) const
{
    m_panel.draw(target);
    const auto area = m_panel.contentArea();

    const auto incident = m_power.incident();
    const sf::Color status = incident == Incident::None                                       ? theme::Ok
                             : incident == Incident::Overload || incident == Incident::Blackout ? theme::Danger
                                                                                                : theme::Warning;
    ui::drawText(target, m_font, ui::utf8(m_power.describe()), theme::FontLarge,
                 {area.position.x, area.position.y + StatusHeight / 2.f - 4.f}, status);

    const float grid = m_power.grid();
    const bool nominal = grid >= control::PowerSystem::GridCapacity;
    drawBar(target, 0, "RÉSEAU", grid / 100.f, nominal ? "NOMINAL" : percent(grid),
            grid <= 0.f ? theme::Danger : nominal ? theme::Ok : theme::Warning);

    const char* generator = m_power.generator() == Generator::On         ? "EN LIGNE"
                            : m_power.generator() == Generator::Starting ? "DÉMARRAGE"
                                                                         : "ARRÊTÉ";
    drawBar(target, 1, "GÉNÉRATEUR", m_power.generatorPower() / 100.f, generator,
            m_power.generator() == Generator::On         ? theme::Ok
            : m_power.generator() == Generator::Starting ? theme::Accent
                                                         : theme::TextDim);

    const float charge = m_power.charge();
    drawBar(target, 2, "CONDENSATEURS", charge, percent(100.f * charge),
            charge < 0.25f ? theme::Danger : charge < 0.6f ? theme::Warning : theme::FrameFocus);
    drawBar(target, 3, "DEMANDE", m_power.demand() / 100.f, percent(m_power.demand()), theme::Accent);
    drawBar(target, 4, "FOURNIE", m_power.delivered() / 100.f, percent(m_power.delivered()),
            m_power.ratio() < 0.99f ? theme::Danger : theme::Ok);

    m_generatorButton.draw(target);
    m_breakerButton.draw(target);
    m_crankCloseButton.draw(target);
    m_crankOpenButton.draw(target);
}

} // namespace sgc
