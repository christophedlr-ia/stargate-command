#include "scenes/MainScene.hpp"

#include "core/Paths.hpp"

#include "core/Application.hpp"
#include "dial/GateNetwork.hpp"
#include "gate/GateTheme.hpp"
#include "gate/Glyphs.hpp"
#include "ui/Draw.hpp"
#include "ui/Theme.hpp"

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/VertexArray.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <random>

namespace sgc {

namespace {

// Screen layout (logical coordinates, 1600x900).
constexpr float Margin = 20.f;
constexpr float HeaderBottom = 64.f;
constexpr float StatusHeight = 44.f;
constexpr float SideWidth = 580.f;
constexpr float CommandHeight = 226.f;
constexpr float CommandButtonHeight = 36.f;
constexpr float CommandGap = 8.f;
constexpr float ButtonHeight = 46.f;
constexpr float Gap = 12.f;
constexpr float AddressHeight = 56.f; // address slots under the gate
constexpr float KeyHelpHeight = 22.f;
constexpr float ErrorFlashDuration = 1.2f;

ui::StatusBar::Level toLevel(control::GateController::Severity severity)
{
    switch (severity) {
    case control::GateController::Severity::Success:
        return ui::StatusBar::Level::Success;
    case control::GateController::Severity::Warning:
        return ui::StatusBar::Level::Warning;
    case control::GateController::Severity::Error:
        return ui::StatusBar::Level::Error;
    case control::GateController::Severity::Info:
        break;
    }
    return ui::StatusBar::Level::Info;
}

} // namespace

MainScene::MainScene(Application& app)
    : Scene(app)
    , m_font(app.resources().font())
    , m_gatePanel(m_font, ui::utf8("PORTE DES ÉTOILES"))
    , m_addressDisplay(m_font)
    , m_commandPanel(m_font, ui::utf8("COMMANDES"))
    , m_bookWindow(m_font, m_book)
    , m_dialog(m_font)
    , m_composePanel(m_font, ui::utf8("COMPOSITION MANUELLE"))
    , m_eraseButton(m_font, ui::utf8("EFFACER"))
    , m_abortButton(m_font, ui::utf8("ABANDON"), ui::Button::Style::Danger)
    , m_statusBar(m_font)
    , m_gateControl(m_gate, m_systems, m_power)
    , m_diagnostic(m_gate, m_systems, m_gateControl)
    , m_diagnosticPanel(m_font, m_diagnostic, m_systems)
    , m_telemetry(m_gateControl, m_systems)
    , m_telemetryPanel(m_font, m_telemetry)
    , m_gateSounds(m_audio, m_gate, m_gateControl)
    , m_journalPanel(m_font, m_log)
    , m_powerPanel(m_font, m_power)
    , m_settingsPanel(m_font, app.settings())
{
    addCommand("COMPOSER", ui::Button::Style::Accent, [this] { setSidePanel(SidePanel::Compose); });
    addCommand("RÉPERTOIRE", ui::Button::Style::Normal, [this] { m_bookWindow.open(); });
    addCommand("JOURNAL", ui::Button::Style::Normal, [this] { setSidePanel(SidePanel::Journal); });
    addCommand("DIAGNOSTIC", ui::Button::Style::Normal, [this] { setSidePanel(SidePanel::Diagnostic); });
    addCommand("TÉLÉMÉTRIE", ui::Button::Style::Normal, [this] { setSidePanel(SidePanel::Telemetry); });
    addCommand("ÉNERGIE", ui::Button::Style::Normal, [this] { setSidePanel(SidePanel::Power); });
    addCommand("PARAMÈTRES", ui::Button::Style::Normal, [this] { setSidePanel(SidePanel::Settings); });
    m_irisButton = &addCommand("FERMER L'IRIS", ui::Button::Style::Normal, [this] {
        auto& iris = m_gate.iris();
        if (m_systems.hasFault(control::GateSystems::System::Iris)) {
            notify("L'iris ne répond pas", ui::StatusBar::Level::Error, "PORTE");
            return;
        }
        if (!m_power.hasMainPower()) {
            rejectInput("Iris sans courant : utiliser la commande manuelle du panneau ÉNERGIE");
            return;
        }
        iris.toggle();
        notify(iris.isClosedOrClosing() ? "Fermeture de l'iris" : "Ouverture de l'iris", ui::StatusBar::Level::Info,
               "PORTE");
    });
    addCommand("COUPER VORTEX", ui::Button::Style::Danger, [this] { m_gateControl.abort(); });
    addCommand("QUITTER", ui::Button::Style::Danger, [this] { this->app().quit(); });

    // Address book.
    m_bookWindow.setOnChoose([this](std::size_t index) { return prepareDial(index); });
    m_bookWindow.setOnAdd([this] { addEntry(); });
    m_bookWindow.setOnEdit([this](std::size_t index) { editEntry(index); });
    m_bookWindow.setOnDelete([this](std::size_t index) { deleteEntry(index); });

    // Persistence: start from the saved book when there is one.
    m_bookPath = dial::AddressBook::defaultPath();
    m_book.load(m_bookPath);
    // Only gates of the internal registry answer (#29); the address book only
    // provides the name shown for a known address.
    m_gateControl.setResolver([this](const dial::Address& address) -> const dial::Destination* {
        const dial::Destination* gate = dial::findDestination(address);
        if (!gate)
            return nullptr;
        if (const auto index = m_book.indexOf(address))
            return &m_book.at(*index);
        return gate;
    });

    // Manual dialing.
    m_dhd.setOnGlyph([this](int glyph) { onGlyph(glyph); });
    m_dhd.setOnDial([this] { onDial(); });
    m_dhd.setOnErase([this] { onErase(); });
    m_dhd.setOnAbort([this] { m_gateControl.abort(); });
    m_eraseButton.setOnClick([this] {
        if (m_gateControl.isIdle()) {
            m_input.clear();
            notify(("Adresse effacée"));
        }
    });
    m_abortButton.setOnClick([this] { m_gateControl.abort(); });
    m_diagnostic.setOnMessage([this](const std::string& text, control::GateController::Severity severity) {
        notify(text, toLevel(severity), "DIAGNOSTIC");
    });
    m_gateControl.setOnMessage([this](const std::string& text, control::GateController::Severity severity) {
        notify(text, toLevel(severity), "PORTE");
    });

    m_power.setOnMessage([this](const std::string& text, control::PowerSystem::Severity severity) {
        notify(text, static_cast<ui::StatusBar::Level>(severity), "ÉNERGIE");
    });
    m_powerPanel.setOnCrank([this](bool close) { crankIris(close); });
    schedulePowerIncidents();

    // SGC_TIME_SCALE speeds up simulated durations, for testing; it takes
    // precedence over the setting.
    if (const char* scale = std::getenv("SGC_TIME_SCALE")) {
        m_gateControl.setTimeScale(static_cast<float>(std::atof(scale)));
        m_timeScaleForced = true;
    }
    m_settingsPanel.setOnChange([this](bool display) { settingsChanged(display); });
    applySettings();

    scheduleArrival();
    scheduleFault();
    m_gateControl.setOnImpact([this] { m_audio.play(audio::AudioEngine::Sfx::IrisImpact); });
    m_journalPanel.setOnExport([this](const auto& entries) { exportJournal(entries); });

    m_widgets = {&m_dhd, &m_eraseButton, &m_abortButton};
    for (auto& button : m_commands)
        m_widgets.push_back(button.get());

    layout();
    setSidePanel(SidePanel::Compose);
    syncDialingWidgets();
    updateGateState();
    notify(("Système en ligne. Bienvenue au SGC."), ui::StatusBar::Level::Success);
}

ui::Button& MainScene::addCommand(const std::string& label, ui::Button::Style style,
                                  std::function<void()> action)
{
    auto button = std::make_unique<ui::Button>(m_font, ui::utf8(label), style);
    button->setOnClick(std::move(action));
    m_commands.push_back(std::move(button));
    return *m_commands.back();
}

void MainScene::layout()
{
    const sf::Vector2f size = Application::LogicalSize;
    const float contentBottom = size.y - StatusHeight - Margin;
    const float sideX = size.x - Margin - SideWidth;

    // Gate panel: the gate, then the address slots underneath.
    m_gatePanel.setBounds({{Margin, HeaderBottom + Margin},
                           {sideX - 2.f * Margin, contentBottom - HeaderBottom - Margin}});
    const auto gateArea = m_gatePanel.contentArea();
    const float gateHeight = gateArea.size.y - AddressHeight - Gap;
    const float gateRadius = std::min(gateArea.size.x, gateHeight) / 2.f / gate::geometry::ChevronExtent;
    m_gate.setGeometry({gateArea.getCenter().x, gateArea.position.y + gateHeight / 2.f}, gateRadius);
    m_addressDisplay.setBounds({{gateArea.position.x + 10.f, gateArea.position.y + gateArea.size.y - AddressHeight},
                                {gateArea.size.x - 20.f, AddressHeight}});

    // Command buttons, two per row.
    m_commandPanel.setBounds({{sideX, HeaderBottom + Margin}, {SideWidth, CommandHeight}});
    const auto commandArea = m_commandPanel.contentArea();
    const float buttonWidth = (commandArea.size.x - 2.f * Gap) / 3.f;
    for (std::size_t i = 0; i < m_commands.size(); ++i) {
        const float column = static_cast<float>(i % 3);
        const float row = static_cast<float>(i / 3);
        m_commands[i]->setBounds({{commandArea.position.x + column * (buttonWidth + Gap),
                                   commandArea.position.y + row * (CommandButtonHeight + CommandGap)},
                                  {buttonWidth, CommandButtonHeight}});
    }

    // Side panels, all at the same place.
    const float sideTop = HeaderBottom + Margin + CommandHeight + Margin;
    const sf::FloatRect sideBounds({sideX, sideTop}, {SideWidth, contentBottom - sideTop});
    m_composePanel.setBounds(sideBounds);
    m_diagnosticPanel.setBounds(sideBounds);
    m_telemetryPanel.setBounds(sideBounds);
    m_journalPanel.setBounds(sideBounds);
    m_powerPanel.setBounds(sideBounds);
    m_settingsPanel.setBounds(sideBounds);
    const auto composeArea = m_composePanel.contentArea();
    const float buttonsY = composeArea.position.y + composeArea.size.y - ButtonHeight;
    const float dhdHeight = composeArea.size.y - ButtonHeight - KeyHelpHeight - Gap;
    const float dhdSize = std::min(composeArea.size.x, dhdHeight);
    m_dhd.setBounds({{composeArea.getCenter().x - dhdSize / 2.f, composeArea.position.y + (dhdHeight - dhdSize) / 2.f},
                     {dhdSize, dhdSize}});
    m_eraseButton.setBounds({{composeArea.position.x, buttonsY}, {buttonWidth, ButtonHeight}});
    m_abortButton.setBounds({{composeArea.position.x + buttonWidth + Gap, buttonsY}, {buttonWidth, ButtonHeight}});

    m_statusBar.setBounds({{0.f, size.y - StatusHeight}, {size.x, StatusHeight}});
}

void MainScene::notAvailable(const std::string& module, const std::string& feature)
{
    notify(("Module « " + module + " » non disponible (" + feature + ")"),
                           ui::StatusBar::Level::Warning);
}

std::string MainScene::prepareDial(std::size_t entry)
{
    if (!m_gateControl.isIdle()) {
        m_audio.play(audio::AudioEngine::Sfx::ErrorBuzz);
        return "Porte en service : attendre la fin de la connexion ou l'interrompre";
    }
    const auto& destination = m_book.at(entry);
    m_input = destination.address;
    m_errorFlash = 0.f;
    setSidePanel(SidePanel::Compose);
    notify("DHD prêt pour " + destination.displayName() + " : appuyer sur le bouton central ou Entrée",
           ui::StatusBar::Level::Info, "RÉPERTOIRE");
    return {};
}

void MainScene::scheduleArrival()
{
    // Idle time between unscheduled activations, in seconds.
    float low = 180.f, high = 480.f;
    switch (app().settings().arrivals) {
    case Settings::Arrivals::Never:
        m_nextArrival = std::numeric_limits<float>::infinity();
        return;
    case Settings::Arrivals::Rare:
        low = 480.f, high = 900.f;
        break;
    case Settings::Arrivals::Normal:
        break;
    case Settings::Arrivals::Frequent:
        low = 60.f, high = 180.f;
        break;
    }
    m_nextArrival = std::uniform_real_distribution<float>(low, high)(m_random);
}

void MainScene::applySettings()
{
    const Settings& settings = app().settings();
    m_audio.setVolume(static_cast<float>(settings.volume));
    m_audio.setMuted(settings.muted);
    if (!m_timeScaleForced)
        m_gateControl.setTimeScale(settings.timeScale);
}

void MainScene::settingsChanged(bool display)
{
    applySettings();
    scheduleArrival();
    if (app().settings().powerIncidents != m_powerIncidents)
        schedulePowerIncidents();
    if (display)
        app().requestDisplayUpdate();
    if (!app().saveSettings())
        notify("Échec de l'enregistrement des paramètres : " + Settings::defaultPath().string(),
               ui::StatusBar::Level::Error);
}

void MainScene::notify(const std::string& text, ui::StatusBar::Level level, const char* source)
{
    m_statusBar.setMessage(ui::utf8(text), level);
    // Both enums list the levels in the same order.
    m_log.add(static_cast<EventLog::Level>(level), source, text);
}

void MainScene::exportJournal(const std::vector<const EventLog::Entry*>& entries)
{
    std::string stamp = EventLog::formatTime(std::chrono::system_clock::now(), true);
    std::ranges::replace(stamp, ' ', '-');
    std::erase(stamp, ':');
    const auto path = dataDirectory() / ("journal-" + stamp + ".txt");
    if (EventLog::exportTo(path, entries))
        notify("Journal exporté (" + std::to_string(entries.size()) + " événements) : " + path.string(),
               ui::StatusBar::Level::Success, "JOURNAL");
    else
        notify("Échec de l'export du journal : " + path.string(), ui::StatusBar::Level::Error, "JOURNAL");
}

void MainScene::schedulePowerIncidents()
{
    m_powerIncidents = app().settings().powerIncidents;
    switch (m_powerIncidents) {
    case Settings::Arrivals::Never:
        m_power.setIncidentDelay(std::numeric_limits<float>::infinity(), std::numeric_limits<float>::infinity());
        break;
    case Settings::Arrivals::Rare:
        m_power.setIncidentDelay(2400.f, 4800.f);
        break;
    case Settings::Arrivals::Normal:
        m_power.setIncidentDelay(1200.f, 2400.f);
        break;
    case Settings::Arrivals::Frequent:
        m_power.setIncidentDelay(480.f, 900.f);
        break;
    }
}

void MainScene::updatePower(float dt)
{
    m_power.setTransformerFault(m_systems.hasFault(control::GateSystems::System::Power));
    m_power.update(dt, m_gateControl.timeScale(), m_gateControl.powerDemand());

    const bool mainPower = m_power.hasMainPower();
    if (mainPower != m_mainPower)
        m_audio.play(audio::AudioEngine::Sfx::Breaker);
    m_mainPower = mainPower;
    m_audio.setLoop(audio::AudioEngine::Loop::GeneratorHum,
                    m_power.generator() != control::PowerSystem::Generator::Off);
    const float target = mainPower ? 0.f : 1.f;
    m_emergency += std::clamp(target - m_emergency, -2.f * dt, 2.f * dt);
}

void MainScene::crankIris(bool close)
{
    if (m_power.hasMainPower())
        return;
    if (m_systems.hasFault(control::GateSystems::System::Iris)) {
        notify("Iris bloqué : la manivelle ne tourne pas", ui::StatusBar::Level::Error, "PORTE");
        return;
    }
    auto& iris = m_gate.iris();
    if (iris.state() == (close ? gate::Iris::State::Closed : gate::Iris::State::Open)) {
        notify(close ? "L'iris est déjà fermé" : "L'iris est déjà ouvert");
        return;
    }
    iris.crank(close);
    notify(close ? "Fermeture manuelle de l'iris" : "Ouverture manuelle de l'iris", ui::StatusBar::Level::Info,
           "PORTE");
}

void MainScene::scheduleFault()
{
    m_nextFault = std::uniform_real_distribution<float>(900.f, 2400.f)(m_random);
}

void MainScene::saveBook()
{
    if (!m_book.save(m_bookPath))
        notify(("Échec de l'enregistrement du répertoire : " + m_bookPath.string()),
                               ui::StatusBar::Level::Error, "RÉPERTOIRE");
}

void MainScene::addEntry()
{
    m_dialog.setOnSave([this](const dial::Destination& entry) {
        if (std::string error = m_book.check(entry); !error.empty())
            return error;
        m_book.add(entry);
        saveBook();
        const std::size_t index = m_book.size() - 1;
        m_bookWindow.refresh(index);
        notify("Destination ajoutée : " + m_book.at(index).displayName(), ui::StatusBar::Level::Success, "RÉPERTOIRE");
        return std::string{};
    });
    // Starts from the address entered on the DHD if it is a new one.
    m_dialog.open("NOUVELLE DESTINATION", {"", "", m_book.indexOf(m_input) ? dial::Address{} : m_input});
}

void MainScene::editEntry(std::size_t index)
{
    const auto& current = m_book.at(index);
    m_dialog.setOnSave([this, index](const dial::Destination& entry) {
        if (std::string error = m_book.check(entry, index); !error.empty())
            return error;
        m_book.replace(index, entry);
        saveBook();
        m_bookWindow.refresh(index);
        notify("Destination modifiée : " + m_book.at(index).displayName(), ui::StatusBar::Level::Success, "RÉPERTOIRE");
        return std::string{};
    });
    m_dialog.open("MODIFIER : " + current.displayName(), current);
}

void MainScene::deleteEntry(std::size_t index)
{
    const std::string name = m_book.at(index).displayName();
    m_book.remove(index);
    saveBook();
    m_bookWindow.refresh(m_book.size() > 0 ? std::optional(std::min(index, m_book.size() - 1)) : std::nullopt);
    notify("Destination supprimée : " + name, ui::StatusBar::Level::Success, "RÉPERTOIRE");
}

void MainScene::setSidePanel(SidePanel panel)
{
    m_sidePanel = panel;
    const bool compose = panel == SidePanel::Compose;
    m_dhd.setVisible(compose);
    m_eraseButton.setVisible(compose);
    m_abortButton.setVisible(compose);

    m_dhd.setFocused(compose); // keyboard dialing right away
}

void MainScene::rejectInput(const std::string& reason)
{
    m_errorFlash = ErrorFlashDuration;
    m_audio.play(audio::AudioEngine::Sfx::ErrorBuzz);
    notify((reason), ui::StatusBar::Level::Warning);
}

void MainScene::onGlyph(int glyph)
{
    if (!m_gateControl.isIdle()) {
        rejectInput("Porte en service : utiliser ABANDON pour interrompre");
        return;
    }
    if (const auto error = dial::checkAppend(m_input, glyph); error != dial::AddressError::None) {
        rejectInput(dial::describe(error));
        return;
    }
    m_input.push_back(glyph);
    m_errorFlash = 0.f;
    m_audio.play(audio::AudioEngine::Sfx::DhdKey);
    const std::string position = std::to_string(m_input.size());
    if (glyph == gate::PointOfOrigin)
        notify(("Point d'origine saisi : adresse prête, appuyer sur le bouton central"));
    else
        notify(("Symbole " + position + " : " + std::string(gate::glyphName(glyph))));
}

void MainScene::onErase()
{
    if (m_gateControl.isIdle() && !m_input.empty()) {
        m_input.pop_back();
        m_errorFlash = 0.f;
    }
}

void MainScene::onDial()
{
    if (!m_gateControl.isIdle()) {
        rejectInput("Porte en service : utiliser ABANDON pour interrompre");
        return;
    }
    if (const auto error = dial::validate(m_input); error != dial::AddressError::None) {
        rejectInput(dial::describe(error));
        return;
    }
    m_audio.play(audio::AudioEngine::Sfx::DhdKey);
    m_gateControl.dial(m_input);
}

void MainScene::syncDialingWidgets()
{
    const bool idle = m_gateControl.isIdle();
    const bool incoming = m_gateControl.direction() == control::GateController::Direction::Incoming;
    static const dial::Address Hidden;
    // The address of a calling gate is unknown.
    const dial::Address& shown = idle ? m_input : incoming ? Hidden : m_gateControl.address();

    m_addressDisplay.setAddress(shown);
    m_addressDisplay.setLockedCount(incoming ? 0 : m_gateControl.lockedCount());
    m_addressDisplay.setError(m_errorFlash > 0.f);

    std::string caption = "ADRESSE";
    if (incoming && !idle)
        caption = "ENTRANTE";
    else if (const auto* destination = m_gateControl.destination();
        destination && m_gateControl.state() == control::GateController::State::Connected)
        caption = "VERS " + destination->displayName();
    else if (m_gateControl.state() == control::GateController::State::Maintenance)
        caption = "MAINTENANCE";
    else if (!idle)
        caption = "NUMÉROTATION";
    m_addressDisplay.setCaption(ui::utf8(caption));

    m_dhd.clearLit();
    for (const int glyph : shown)
        m_dhd.setLit(glyph, true);
    m_dhd.setDialReady(idle && dial::isComplete(m_input));
    m_dhd.setDialActive(!idle);

    m_eraseButton.setEnabled(idle && !m_input.empty());
    m_abortButton.setEnabled(!idle && m_gateControl.state() != control::GateController::State::Closing);
}

void MainScene::updateGateState()
{
    m_irisButton->setLabel(ui::utf8(m_gate.iris().isClosedOrClosing() ? "OUVRIR L'IRIS" : "FERMER L'IRIS"));
    m_connectionText.clear();
    m_codeText.clear();
    if (m_gateControl.state() == control::GateController::State::Connected) {
        const int seconds = static_cast<int>(std::ceil(m_gateControl.remainingTime()));
        char countdown[16];
        std::snprintf(countdown, sizeof countdown, "%02d:%02d", seconds / 60, seconds % 60);
        const bool incoming = m_gateControl.direction() == control::GateController::Direction::Incoming;
        m_connectionText = ui::utf8(std::string(incoming ? "VORTEX ENTRANT" : "VORTEX SORTANT") + "  " + countdown);
        if (const auto& code = m_gateControl.receivedCode())
            m_codeText = ui::utf8("CODE " + code->code + " : " + (code->sender.empty() ? "INCONNU" : code->sender));
    }

    const std::string state = control::GateController::describe(m_gateControl.state(), m_gateControl.direction());
    m_statusBar.setState(ui::utf8("PORTE : " + state));
}

void MainScene::handleEvent(const sf::Event& event)
{
    auto heldFlag = [this](sf::Keyboard::Key code) -> bool* {
        if (code == sf::Keyboard::Key::Enter)
            return &m_enterHeld;
        if (code == sf::Keyboard::Key::Escape)
            return &m_escapeHeld;
        return nullptr;
    };
    if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        if (bool* held = heldFlag(key->code)) {
            if (*held)
                return;
            *held = true;
        }
    } else if (const auto* released = event.getIf<sf::Event::KeyReleased>()) {
        if (bool* held = heldFlag(released->code))
            *held = false;
    } else if (event.is<sf::Event::FocusLost>()) {
        m_enterHeld = m_escapeHeld = false;
    }

    if (m_dialog.isOpen()) {
        m_dialog.handleEvent(event);
        return;
    }
    if (m_bookWindow.isOpen()) {
        m_bookWindow.handleEvent(event);
        return;
    }

    // Clicks must reach every widget so they can update their focus.
    const bool broadcast = event.is<sf::Event::MouseButtonPressed>() || event.is<sf::Event::MouseMoved>()
                           || event.is<sf::Event::MouseButtonReleased>();
    for (auto* widget : m_widgets) {
        const bool consumed = widget->handleEvent(event);
        if (consumed && !broadcast)
            return;
    }

    if (m_sidePanel == SidePanel::Diagnostic)
        m_diagnosticPanel.handleEvent(event);
    if (m_sidePanel == SidePanel::Journal)
        m_journalPanel.handleEvent(event);
    if (m_sidePanel == SidePanel::Power)
        m_powerPanel.handleEvent(event);
    if (m_sidePanel == SidePanel::Settings)
        m_settingsPanel.handleEvent(event);

    // F4 triggers a power incident.
    if (const auto* key = event.getIf<sf::Event::KeyPressed>(); key && key->code == sf::Keyboard::Key::F4) {
        m_power.triggerIncident();
        return;
    }

    // F3 injects a random fault (hidden until a diagnostic).
    if (const auto* key = event.getIf<sf::Event::KeyPressed>(); key && key->code == sf::Keyboard::Key::F3) {
        if (m_systems.injectRandom(m_random))
            notify(("Panne simulée injectée"), ui::StatusBar::Level::Warning);
        return;
    }

    // M mutes or restores the sound.
    if (const auto* key = event.getIf<sf::Event::KeyPressed>(); key && key->code == sf::Keyboard::Key::M) {
        app().settings().muted = !app().settings().muted;
        app().saveSettings();
        applySettings();
        notify(m_audio.isMuted() ? "Son coupé (M pour le rétablir)" : "Son rétabli");
        return;
    }

    // F2 simulates an unscheduled incoming activation.
    if (const auto* key = event.getIf<sf::Event::KeyPressed>(); key && key->code == sf::Keyboard::Key::F2) {
        m_gateControl.incoming();
        return;
    }

    // Escape aborts dialing from anywhere.
    if (const auto* key = event.getIf<sf::Event::KeyPressed>(); key && key->code == sf::Keyboard::Key::Escape)
        m_gateControl.abort();
}

void MainScene::update(float dt)
{
    m_errorFlash = std::max(0.f, m_errorFlash - dt);
    m_diagnostic.update(dt);
    m_telemetry.update(dt);
    m_gateSounds.update();
    m_audio.update(dt);
    if (m_sidePanel == SidePanel::Journal)
        m_journalPanel.update(dt);
    if (m_sidePanel == SidePanel::Power)
        m_powerPanel.update(dt);
    if (m_sidePanel == SidePanel::Settings)
        m_settingsPanel.update(dt);
    if (m_sidePanel == SidePanel::Diagnostic)
        m_diagnosticPanel.update(dt);
    // Random wear: a hidden fault every 15 to 40 minutes.
    m_nextFault -= dt * m_gateControl.timeScale();
    if (m_nextFault <= 0.f) {
        if (app().settings().randomFaults)
            m_systems.injectRandom(m_random);
        scheduleFault();
    }
    if (m_gateControl.isIdle()) {
        m_nextArrival -= dt * m_gateControl.timeScale();
        if (m_nextArrival <= 0.f) {
            m_gateControl.incoming();
            scheduleArrival();
        }
    }
    m_bookWindow.update(dt);
    m_dialog.update(dt);
    m_time += dt;
    updatePower(dt);
    m_gateControl.update(dt);
    m_gate.update(dt);
    syncDialingWidgets();
    updateGateState();
    for (auto* widget : m_widgets)
        widget->update(dt);
    m_statusBar.update(dt);
}

void MainScene::draw(sf::RenderTarget& target) const
{
    drawBackground(target);
    drawHeader(target);

    m_gatePanel.draw(target);
    m_gate.draw(target);
    m_addressDisplay.draw(target);
    if (!m_connectionText.isEmpty()) {
        const auto area = m_gatePanel.contentArea();
        // Top left corner, clear of the gate's top chevron.
        ui::drawText(target, m_font, m_connectionText, theme::FontNormal, {area.position.x + 4.f, area.position.y + 12.f},
                     theme::Accent);
        ui::drawText(target, m_font, m_codeText, theme::FontSmall, {area.position.x + 4.f, area.position.y + 38.f},
                     theme::TextDim);
    }

    m_commandPanel.draw(target);
    if (m_sidePanel == SidePanel::Power) {
        m_powerPanel.draw(target);
    } else if (m_sidePanel == SidePanel::Settings) {
        m_settingsPanel.draw(target);
    } else if (m_sidePanel == SidePanel::Journal) {
        m_journalPanel.draw(target);
    } else if (m_sidePanel == SidePanel::Telemetry) {
        m_telemetryPanel.draw(target);
    } else if (m_sidePanel == SidePanel::Diagnostic) {
        m_diagnosticPanel.draw(target);
    } else {
        m_composePanel.draw(target);
        const auto area = m_composePanel.contentArea();
        ui::drawText(target, m_font,
                     ui::utf8("Clavier : flèches, Espace, Entrée, Retour arrière, Échap"),
                     theme::FontSmall,
                     {area.getCenter().x, area.position.y + area.size.y - ButtonHeight - Gap / 2.f - KeyHelpHeight / 2.f},
                     theme::TextDim, ui::Align::Center);
    }
    for (const auto* widget : m_widgets)
        widget->draw(target);

    drawEmergencyLight(target);
    m_statusBar.draw(target);
    m_bookWindow.draw(target);
    m_dialog.draw(target);
}

void MainScene::drawBackground(sf::RenderTarget& target) const
{
    const sf::Vector2f size = Application::LogicalSize;

    sf::RectangleShape bg(size);
    bg.setFillColor(theme::Background);
    target.draw(bg);

    constexpr float step = 40.f;
    sf::VertexArray grid(sf::PrimitiveType::Lines);
    for (float x = 0.f; x <= size.x; x += step) {
        grid.append({{x, 0.f}, theme::Grid});
        grid.append({{x, size.y}, theme::Grid});
    }
    for (float y = 0.f; y <= size.y; y += step) {
        grid.append({{0.f, y}, theme::Grid});
        grid.append({{size.x, y}, theme::Grid});
    }
    target.draw(grid);
}

void MainScene::drawEmergencyLight(sf::RenderTarget& target) const
{
    if (m_emergency <= 0.f)
        return;
    const float pulse = 0.5f + 0.5f * std::sin(m_time * 3.f);
    sf::RectangleShape light(Application::LogicalSize);
    light.setFillColor(sf::Color(150, 0, 0, static_cast<std::uint8_t>(m_emergency * (30.f + 30.f * pulse))));
    target.draw(light);
}

void MainScene::drawHeader(sf::RenderTarget& target) const
{
    const sf::Vector2f size = Application::LogicalSize;

    sf::RectangleShape bar({size.x, HeaderBottom});
    bar.setFillColor(theme::Panel);
    target.draw(bar);

    sf::RectangleShape line({size.x, theme::FrameThickness});
    line.setPosition({0.f, HeaderBottom - theme::FrameThickness});
    line.setFillColor(theme::Frame);
    target.draw(line);

    // Amber accent under the title.
    sf::RectangleShape accent({260.f, 3.f});
    accent.setPosition({Margin, HeaderBottom - 5.f});
    accent.setFillColor(theme::Accent);
    target.draw(accent);

    const float midY = HeaderBottom / 2.f;
    ui::drawText(target, m_font, "STARGATE COMMAND", theme::FontTitle, {Margin, midY}, theme::Accent);
    ui::drawText(target, m_font, ui::utf8("CONTRÔLE DE LA PORTE  //  v" SGC_VERSION), theme::FontNormal,
                 {size.x - Margin, midY}, theme::TextDim, ui::Align::Right);

    // Blinking power alert.
    if (m_power.incident() != control::PowerSystem::Incident::None) {
        const sf::Color color = m_power.grid() <= 0.f ? theme::Danger : theme::Warning;
        if (std::fmod(m_time, 1.f) < 0.65f)
            ui::drawText(target, m_font, ui::utf8(m_power.describe()), theme::FontLarge, {size.x / 2.f, midY}, color,
                         ui::Align::Center);
    }
}

} // namespace sgc
