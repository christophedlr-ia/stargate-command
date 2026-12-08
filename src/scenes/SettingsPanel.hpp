#pragma once

#include "core/Settings.hpp"
#include "ui/Button.hpp"
#include "ui/Panel.hpp"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace sgc {

/// Side panel of the settings: one row per preference, changed with the
/// arrow buttons and applied at once.
class SettingsPanel {
public:
    /// Called after a change; `display` is true when the window must be rebuilt.
    using ChangeHandler = std::function<void(bool display)>;

    SettingsPanel(const sf::Font& font, Settings& settings);

    void setBounds(const sf::FloatRect& bounds);
    void setOnChange(ChangeHandler handler) { m_onChange = std::move(handler); }
    void handleEvent(const sf::Event& event);
    void update(float dt);
    void draw(sf::RenderTarget& target) const;

private:
    struct Row {
        const char* label;
        std::function<std::string()> value;
        std::function<void(int step)> change; // -1 or +1
        bool display = false;
        std::unique_ptr<ui::Button> previous;
        std::unique_ptr<ui::Button> next;
    };

    void addRow(const char* label, std::function<std::string()> value, std::function<void(int)> change,
                bool display = false);
    void changed(bool display);

    const sf::Font& m_font;
    Settings& m_settings;
    ui::Panel m_panel;
    std::vector<Row> m_rows;
    ui::Button m_defaultsButton;
    std::vector<sf::Vector2u> m_resolutions;
    ChangeHandler m_onChange;
};

} // namespace sgc
