#pragma once

#include "core/Scene.hpp"
#include "dial/Address.hpp"
#include "dial/AddressBook.hpp"
#include "control/GateController.hpp"
#include "gate/GateView.hpp"
#include "control/Diagnostic.hpp"
#include "scenes/AddressBookWindow.hpp"
#include "scenes/DestinationDialog.hpp"
#include "audio/AudioEngine.hpp"
#include "audio/GateSounds.hpp"
#include "core/EventLog.hpp"
#include "scenes/DiagnosticPanel.hpp"
#include "scenes/JournalPanel.hpp"
#include "scenes/PowerPanel.hpp"
#include "scenes/SettingsPanel.hpp"
#include "scenes/TelemetryPanel.hpp"
#include "ui/AddressDisplay.hpp"
#include "ui/Button.hpp"
#include "ui/DhdWidget.hpp"
#include "ui/Panel.hpp"
#include "ui/StatusBar.hpp"

#include <random>
#include <memory>
#include <string>
#include <vector>

namespace sgc {

/// Main control room screen: gate view with the address being dialed, command
/// panel, and a side panel showing the DHD or one of the tools. The address
/// book opens in a window above it.
class MainScene : public Scene {
public:
    explicit MainScene(Application& app);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& target) const override;

private:
    void layout();
    ui::Button& addCommand(const std::string& label, ui::Button::Style style, std::function<void()> action);
    void notAvailable(const std::string& module, const std::string& feature);

    // Address book
    /// Loads a destination's address on the DHD. Returns an error message.
    std::string prepareDial(std::size_t entry);
    void addEntry();
    void editEntry(std::size_t index);
    void deleteEntry(std::size_t index);
    void saveBook();
    void scheduleArrival();
    enum class SidePanel { Compose, Diagnostic, Telemetry, Journal, Power, Settings };
    void setSidePanel(SidePanel panel);
    void schedulePowerIncidents();
    void updatePower(float dt);
    void crankIris(bool close);
    void scheduleFault();
    void applySettings();
    void settingsChanged(bool display);
    /// Shows a message in the status bar and records it in the event log.
    void notify(const std::string& text, ui::StatusBar::Level level = ui::StatusBar::Level::Info,
                const char* source = "SYSTÈME");
    void exportJournal(const std::vector<const EventLog::Entry*>& entries);
    void onGlyph(int glyph);
    void onDial();
    void onErase();
    void rejectInput(const std::string& reason);
    void syncDialingWidgets();
    void updateGateState();

    void drawBackground(sf::RenderTarget& target) const;
    void drawHeader(sf::RenderTarget& target) const;
    void drawEmergencyLight(sf::RenderTarget& target) const;

    const sf::Font& m_font;

    ui::Panel m_gatePanel;
    gate::GateView m_gate;
    ui::AddressDisplay m_addressDisplay;
    ui::Panel m_commandPanel;
    dial::AddressBook m_book;
    std::filesystem::path m_bookPath;
    AddressBookWindow m_bookWindow;
    DestinationDialog m_dialog; // above the address book window
    ui::Panel m_composePanel;
    ui::DhdWidget m_dhd;
    ui::Button m_eraseButton;
    ui::Button m_abortButton;
    ui::StatusBar m_statusBar;
    std::vector<std::unique_ptr<ui::Button>> m_commands;

    /// Widgets receiving events, in priority order.
    std::vector<ui::Widget*> m_widgets;

    // Enter and Escape act once per press: their auto-repeat must not reach
    // the screen behind a window they have just closed.
    bool m_enterHeld = false;
    bool m_escapeHeld = false;

    control::GateSystems m_systems;
    control::PowerSystem m_power;
    control::GateController m_gateControl;
    control::Diagnostic m_diagnostic;
    DiagnosticPanel m_diagnosticPanel;
    control::Telemetry m_telemetry;
    TelemetryPanel m_telemetryPanel;
    EventLog m_log;
    audio::AudioEngine m_audio;
    audio::GateSounds m_gateSounds;
    JournalPanel m_journalPanel;
    PowerPanel m_powerPanel;
    Settings::Arrivals m_powerIncidents{}; // frequency in use
    bool m_mainPower = true; // last known state
    float m_emergency = 0.f; // emergency lighting, 0 to 1
    float m_time = 0.f;
    SettingsPanel m_settingsPanel;
    bool m_timeScaleForced = false; // SGC_TIME_SCALE overrides the setting
    dial::Address m_input; // address entered on the DHD
    SidePanel m_sidePanel = SidePanel::Compose;
    float m_nextFault = 0.f; // seconds before the next random fault
    std::mt19937 m_random{std::random_device{}()};
    float m_errorFlash = 0.f;
    ui::Button* m_irisButton = nullptr;
    float m_nextArrival = 0.f; // seconds before the next unscheduled activation
    sf::String m_connectionText; // direction and countdown shown over the gate
    sf::String m_codeText;       // identification code of an incoming connection
};

} // namespace sgc
