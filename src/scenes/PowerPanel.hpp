#pragma once

#include "control/PowerSystem.hpp"
#include "ui/Button.hpp"
#include "ui/Panel.hpp"

#include <functional>

namespace sgc {

/// Side panel of the power supply: sources, capacitors and demand, with the
/// generator, the breaker and the hand crank of the iris.
class PowerPanel {
public:
    PowerPanel(const sf::Font& font, control::PowerSystem& power);

    void setBounds(const sf::FloatRect& bounds);
    /// The iris is cranked by hand when there is no power: true to close it.
    void setOnCrank(std::function<void(bool)> callback) { m_onCrank = std::move(callback); }
    void handleEvent(const sf::Event& event);
    void update(float dt);
    void draw(sf::RenderTarget& target) const;

private:
    void drawBar(sf::RenderTarget& target, int row, const char* label, float fraction, const std::string& value,
                 sf::Color color) const;

    const sf::Font& m_font;
    control::PowerSystem& m_power;
    ui::Panel m_panel;
    ui::Button m_generatorButton;
    ui::Button m_breakerButton;
    ui::Button m_crankCloseButton;
    ui::Button m_crankOpenButton;
    std::function<void(bool)> m_onCrank;
};

} // namespace sgc
