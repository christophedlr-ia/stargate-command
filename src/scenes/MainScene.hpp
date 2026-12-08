#pragma once

#include "core/Scene.hpp"
#include "gate/GateView.hpp"
#include "scenes/GateDemo.hpp"
#include "ui/Button.hpp"
#include "ui/ListBox.hpp"
#include "ui/Panel.hpp"
#include "ui/StatusBar.hpp"
#include "ui/TextField.hpp"

#include <memory>
#include <string>
#include <vector>

namespace sgc {

/// Main control room screen: gate view, command panel, destination list and status bar.
class MainScene : public Scene {
public:
    explicit MainScene(Application& app);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& target) const override;

private:
    struct Destination {
        std::string name;
        std::string designation;
    };

    void layout();
    void addCommand(const std::string& label, ui::Button::Style style, std::function<void()> action);
    void refreshDestinations();
    void notAvailable(const std::string& module, const std::string& feature);
    bool handleDemoKey(const sf::Event::KeyPressed& key);
    void updateGateState();

    void drawBackground(sf::RenderTarget& target) const;
    void drawHeader(sf::RenderTarget& target) const;

    const sf::Font& m_font;

    ui::Panel m_gatePanel;
    gate::GateView m_gate;
    ui::Panel m_commandPanel;
    ui::Panel m_destinationPanel;
    ui::TextField m_search;
    ui::ListBox m_destinations;
    ui::StatusBar m_statusBar;
    GateDemo m_demo;
    std::vector<std::unique_ptr<ui::Button>> m_commands;

    /// Widgets receiving events, in priority order.
    std::vector<ui::Widget*> m_widgets;

    std::vector<Destination> m_allDestinations;
    std::vector<std::size_t> m_filtered; // indices into m_allDestinations
};

} // namespace sgc
