#include "scenes/SettingsPanel.hpp"

#include "ui/Draw.hpp"
#include "ui/Theme.hpp"

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Window/VideoMode.hpp>

#include <algorithm>
#include <array>
#include <cstdio>

namespace sgc {

namespace {
constexpr float RowHeight = 42.f;
constexpr float ArrowWidth = 40.f;
constexpr float ValueWidth = 190.f;
constexpr float ButtonHeight = 40.f;
constexpr float Gap = 12.f;

constexpr std::array<float, 5> TimeScales{1.f, 2.f, 5.f, 10.f, 60.f};

/// Index of the closest entry, then moved by `step` within bounds.
template <typename T>
std::size_t stepIndex(const std::vector<T>& values, std::size_t current, int step)
{
    const auto next = static_cast<long>(current) + step;
    return static_cast<std::size_t>(std::clamp(next, 0L, static_cast<long>(values.size()) - 1));
}

const char* yesNo(bool value)
{
    return value ? "OUI" : "NON";
}
} // namespace

SettingsPanel::SettingsPanel(const sf::Font& font, Settings& settings)
    : m_font(font)
    , m_settings(settings)
    , m_panel(font, ui::utf8("PARAMÈTRES"))
    , m_defaultsButton(font, ui::utf8("VALEURS PAR DÉFAUT"))
{
    // Window sizes offered: those that fit on the screen.
    const auto desktop = sf::VideoMode::getDesktopMode().size;
    for (const sf::Vector2u size : {sf::Vector2u{1280, 720}, {1600, 900}, {1920, 1080}, {2560, 1440}, {3840, 2160}})
        if (size.x <= desktop.x && size.y <= desktop.y)
            m_resolutions.push_back(size);
    if (m_resolutions.empty())
        m_resolutions.push_back({1280, 720});

    addRow("RÉSOLUTION", [this] {
        char text[32];
        std::snprintf(text, sizeof text, "%u x %u", m_settings.width, m_settings.height);
        return std::string(text);
    }, [this](int step) {
        std::size_t current = 0;
        for (std::size_t i = 0; i < m_resolutions.size(); ++i)
            if (m_resolutions[i].x <= m_settings.width)
                current = i;
        const auto size = m_resolutions[stepIndex(m_resolutions, current, step)];
        m_settings.width = size.x;
        m_settings.height = size.y;
    }, true);
    addRow("PLEIN ÉCRAN", [this] { return std::string(yesNo(m_settings.fullscreen)); },
           [this](int) { m_settings.fullscreen = !m_settings.fullscreen; }, true);
    addRow("VOLUME", [this] { return std::to_string(m_settings.volume) + " %"; },
           [this](int step) { m_settings.volume = std::clamp(m_settings.volume + 10 * step, 0, 100); });
    addRow("SON", [this] { return std::string(m_settings.muted ? "COUPÉ" : "ACTIVÉ"); },
           [this](int) { m_settings.muted = !m_settings.muted; });
    addRow("VITESSE DE SIMULATION", [this] {
        char text[16];
        std::snprintf(text, sizeof text, "x%g", static_cast<double>(m_settings.timeScale));
        return std::string(text);
    }, [this](int step) {
        const std::vector<float> scales(TimeScales.begin(), TimeScales.end());
        std::size_t current = 0;
        for (std::size_t i = 0; i < scales.size(); ++i)
            if (scales[i] <= m_settings.timeScale)
                current = i;
        m_settings.timeScale = scales[stepIndex(scales, current, step)];
    });
    addRow("ACTIVATIONS ENTRANTES", [this] {
        static const char* names[] = {"JAMAIS", "RARES", "NORMALES", "FRÉQUENTES"};
        return std::string(names[static_cast<int>(m_settings.arrivals)]);
    }, [this](int step) {
        const int next = std::clamp(static_cast<int>(m_settings.arrivals) + step, 0, 3);
        m_settings.arrivals = static_cast<Settings::Arrivals>(next);
    });
    addRow("PANNES ALÉATOIRES", [this] { return std::string(yesNo(m_settings.randomFaults)); },
           [this](int) { m_settings.randomFaults = !m_settings.randomFaults; });

    addRow("INCIDENTS ÉLECTRIQUES", [this] {
        static const char* names[] = {"JAMAIS", "RARES", "NORMAUX", "FRÉQUENTS"};
        return std::string(names[static_cast<int>(m_settings.powerIncidents)]);
    }, [this](int step) {
        const int next = std::clamp(static_cast<int>(m_settings.powerIncidents) + step, 0, 3);
        m_settings.powerIncidents = static_cast<Settings::Arrivals>(next);
    });

    m_defaultsButton.setOnClick([this] {
        const bool displayChanged = m_settings.width != Settings{}.width || m_settings.height != Settings{}.height
                                    || m_settings.fullscreen != Settings{}.fullscreen;
        m_settings = Settings{};
        changed(displayChanged);
    });
}

void SettingsPanel::addRow(const char* label, std::function<std::string()> value, std::function<void(int)> change,
                           bool display)
{
    Row row{label, std::move(value), std::move(change), display,
            std::make_unique<ui::Button>(m_font, "<"), std::make_unique<ui::Button>(m_font, ">")};
    const std::size_t index = m_rows.size();
    row.previous->setOnClick([this, index] {
        m_rows[index].change(-1);
        changed(m_rows[index].display);
    });
    row.next->setOnClick([this, index] {
        m_rows[index].change(+1);
        changed(m_rows[index].display);
    });
    m_rows.push_back(std::move(row));
}

void SettingsPanel::changed(bool display)
{
    if (m_onChange)
        m_onChange(display);
}

void SettingsPanel::setBounds(const sf::FloatRect& bounds)
{
    m_panel.setBounds(bounds);
    const auto area = m_panel.contentArea();
    const float right = area.position.x + area.size.x;
    for (std::size_t i = 0; i < m_rows.size(); ++i) {
        const float y = area.position.y + static_cast<float>(i) * RowHeight + 3.f;
        const float h = RowHeight - 8.f;
        m_rows[i].next->setBounds({{right - ArrowWidth, y}, {ArrowWidth, h}});
        m_rows[i].previous->setBounds({{right - 2.f * ArrowWidth - ValueWidth, y}, {ArrowWidth, h}});
    }
    m_defaultsButton.setBounds({{area.position.x, area.position.y + area.size.y - ButtonHeight},
                                {area.size.x, ButtonHeight}});
}

void SettingsPanel::handleEvent(const sf::Event& event)
{
    for (auto& row : m_rows) {
        row.previous->handleEvent(event);
        row.next->handleEvent(event);
    }
    m_defaultsButton.handleEvent(event);
}

void SettingsPanel::update(float dt)
{
    for (auto& row : m_rows) {
        row.previous->update(dt);
        row.next->update(dt);
    }
    m_defaultsButton.update(dt);
}

void SettingsPanel::draw(sf::RenderTarget& target) const
{
    m_panel.draw(target);
    const auto area = m_panel.contentArea();
    const float right = area.position.x + area.size.x;
    for (std::size_t i = 0; i < m_rows.size(); ++i) {
        const auto& row = m_rows[i];
        const float y = area.position.y + static_cast<float>(i) * RowHeight;
        const float mid = y + RowHeight / 2.f - 1.f;
        ui::drawText(target, m_font, ui::utf8(row.label), theme::FontNormal, {area.position.x, mid}, theme::Text);
        ui::drawText(target, m_font, ui::utf8(row.value()), theme::FontNormal,
                     {right - ArrowWidth - ValueWidth / 2.f, mid}, theme::Accent, ui::Align::Center);
        row.previous->draw(target);
        row.next->draw(target);

        sf::RectangleShape separator({area.size.x, 1.f});
        separator.setPosition({area.position.x, y + RowHeight - 2.f});
        separator.setFillColor(theme::FrameDim);
        target.draw(separator);
    }
    ui::drawText(target, m_font, ui::utf8("Les réglages sont appliqués et enregistrés immédiatement."),
                 theme::FontSmall,
                 {area.position.x, m_defaultsButton.bounds().position.y - Gap - 4.f}, theme::TextDim);
    m_defaultsButton.draw(target);
}

} // namespace sgc
