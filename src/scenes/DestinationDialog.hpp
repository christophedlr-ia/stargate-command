#pragma once

#include "dial/GateNetwork.hpp"
#include "ui/AddressDisplay.hpp"
#include "ui/Button.hpp"
#include "ui/GlyphKeyboard.hpp"
#include "ui/Panel.hpp"
#include "ui/TextField.hpp"

#include <functional>
#include <string>

namespace sgc {

/// Modal dialog editing a destination's name, designation and address. The
/// address is typed on a glyph keyboard. Drawn over the main screen, which
/// keeps running behind it.
class DestinationDialog {
public:
    /// Returns an error message (UTF-8), or an empty string when saved.
    using SaveHandler = std::function<std::string(const dial::Destination&)>;

    explicit DestinationDialog(const sf::Font& font);

    void open(const std::string& title, const dial::Destination& initial);
    void close() { m_open = false; }
    [[nodiscard]] bool isOpen() const { return m_open; }

    void setOnSave(SaveHandler handler) { m_onSave = std::move(handler); }

    /// Consumes every event while open.
    void handleEvent(const sf::Event& event);
    void update(float dt);
    void draw(sf::RenderTarget& target) const;

private:
    void layout();
    void save();
    void appendGlyph(int glyph);
    void setAddress(dial::Address address);

    const sf::Font& m_font;
    ui::Panel m_panel;
    ui::TextField m_name;
    ui::TextField m_designation;
    ui::AddressDisplay m_addressDisplay;
    ui::GlyphKeyboard m_keyboard;
    ui::Button m_saveButton;
    ui::Button m_cancelButton;

    dial::Address m_address;
    sf::String m_error;
    bool m_open = false;
    SaveHandler m_onSave;
};

} // namespace sgc
