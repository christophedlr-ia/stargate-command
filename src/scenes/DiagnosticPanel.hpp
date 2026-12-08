#pragma once

#include "control/Diagnostic.hpp"
#include "ui/Button.hpp"
#include "ui/Panel.hpp"

namespace sgc {

/// Side panel of the diagnostic program: test list, progress and report.
class DiagnosticPanel {
public:
    DiagnosticPanel(const sf::Font& font, control::Diagnostic& diagnostic, const control::GateSystems& systems);

    void setBounds(const sf::FloatRect& bounds);
    void handleEvent(const sf::Event& event);
    void update(float dt);
    void draw(sf::RenderTarget& target) const;

private:
    const sf::Font& m_font;
    control::Diagnostic& m_diagnostic;
    const control::GateSystems& m_systems;
    ui::Panel m_panel;
    ui::Button m_runButton;
    ui::Button m_repairButton;
    float m_time = 0.f; // blink clock
};

} // namespace sgc
