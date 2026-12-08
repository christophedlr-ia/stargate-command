#include "scenes/DiagnosticPanel.hpp"

#include "ui/Draw.hpp"
#include "ui/Theme.hpp"

#include <SFML/Graphics/RectangleShape.hpp>

#include <cmath>

namespace sgc {

namespace {
constexpr float RowHeight = 50.f;
constexpr float ButtonHeight = 46.f;
constexpr float Gap = 12.f;
constexpr float BarHeight = 14.f;

using Status = control::Diagnostic::Status;
using Mode = control::Diagnostic::Mode;
} // namespace

DiagnosticPanel::DiagnosticPanel(const sf::Font& font, control::Diagnostic& diagnostic,
                                 const control::GateSystems& systems)
    : m_font(font)
    , m_diagnostic(diagnostic)
    , m_systems(systems)
    , m_panel(font, ui::utf8("DIAGNOSTIC DE LA PORTE"))
    , m_runButton(font, ui::utf8("LANCER LE DIAGNOSTIC"), ui::Button::Style::Accent)
    , m_repairButton(font, ui::utf8("RÉPARER"), ui::Button::Style::Danger)
{
    m_runButton.setOnClick([this] { m_diagnostic.start(); });
    m_repairButton.setOnClick([this] { m_diagnostic.startRepair(); });
}

void DiagnosticPanel::setBounds(const sf::FloatRect& bounds)
{
    m_panel.setBounds(bounds);
    const auto area = m_panel.contentArea();
    const float y = area.position.y + area.size.y - ButtonHeight;
    const float width = (area.size.x - Gap) / 2.f;
    m_runButton.setBounds({{area.position.x, y}, {width, ButtonHeight}});
    m_repairButton.setBounds({{area.position.x + width + Gap, y}, {width, ButtonHeight}});
}

void DiagnosticPanel::handleEvent(const sf::Event& event)
{
    m_runButton.handleEvent(event);
    m_repairButton.handleEvent(event);
}

void DiagnosticPanel::update(float dt)
{
    m_time += dt;
    const bool idle = m_diagnostic.mode() == Mode::Idle;
    m_runButton.setEnabled(idle);
    m_repairButton.setEnabled(idle && m_systems.detectedCount() > 0);
    m_runButton.update(dt);
    m_repairButton.update(dt);
}

void DiagnosticPanel::draw(sf::RenderTarget& target) const
{
    m_panel.draw(target);
    const auto area = m_panel.contentArea();
    const float right = area.position.x + area.size.x;

    float y = area.position.y;
    for (const auto& test : m_diagnostic.tests()) {
        const char* label = "EN ATTENTE";
        sf::Color color = theme::TextDim;
        switch (test.status) {
        case Status::Pending:
            break;
        case Status::Running:
            label = "EN COURS";
            color = std::fmod(m_time, 0.8f) < 0.5f ? theme::Accent : theme::AccentDim;
            break;
        case Status::Ok:
            label = "OK";
            color = theme::Ok;
            break;
        case Status::Fault:
            label = "DÉFAUT";
            color = theme::Danger;
            break;
        }
        ui::drawText(target, m_font, ui::utf8(test.name), theme::FontNormal, {area.position.x, y + 16.f}, theme::Text);
        ui::drawText(target, m_font, ui::utf8(label), theme::FontNormal, {right, y + 16.f}, color, ui::Align::Right);
        if (!test.detail.empty())
            ui::drawText(target, m_font, ui::utf8(test.detail), theme::FontSmall, {area.position.x + 16.f, y + 38.f},
                         test.status == Status::Fault ? theme::Danger : theme::TextDim);

        sf::RectangleShape separator({area.size.x, 1.f});
        separator.setPosition({area.position.x, y + RowHeight - 2.f});
        separator.setFillColor(theme::FrameDim);
        target.draw(separator);
        y += RowHeight;
    }

    // Progress bar and report.
    y += Gap;
    sf::RectangleShape bar({area.size.x, BarHeight});
    bar.setPosition({area.position.x, y});
    bar.setFillColor(theme::FieldFill);
    bar.setOutlineColor(theme::FrameDim);
    bar.setOutlineThickness(1.f);
    target.draw(bar);
    const bool repairing = m_diagnostic.mode() == Mode::Repairing;
    sf::RectangleShape fill({area.size.x * m_diagnostic.progress(), BarHeight});
    fill.setPosition({area.position.x, y});
    fill.setFillColor(repairing ? theme::Warning : theme::Accent);
    target.draw(fill);

    std::string status = m_diagnostic.report();
    if (m_diagnostic.mode() == Mode::Testing)
        status = "Tests en cours : la porte est indisponible";
    else if (repairing)
        status = "Réparation en cours : la porte est indisponible";
    else if (status.empty())
        status = "Le diagnostic vérifie chaque système sur la porte réelle.";
    const sf::Color statusColor = m_systems.detectedCount() > 0 && !repairing ? theme::Danger : theme::TextDim;
    ui::drawText(target, m_font, ui::elide(m_font, ui::utf8(status), theme::FontSmall, area.size.x), theme::FontSmall,
                 {area.position.x, y + BarHeight + 18.f}, statusColor);

    m_runButton.draw(target);
    m_repairButton.draw(target);
}

} // namespace sgc
