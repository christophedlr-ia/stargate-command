#include "scenes/DestinationDialog.hpp"

#include "core/Application.hpp"
#include "ui/Draw.hpp"
#include "ui/Theme.hpp"

#include <SFML/Graphics/RectangleShape.hpp>

namespace sgc {

namespace {
constexpr sf::Vector2f DialogSize{900.f, 640.f};
constexpr float FieldHeight = 40.f;
constexpr float LabelHeight = 26.f;
constexpr float ButtonHeight = 46.f;
constexpr float Gap = 12.f;
constexpr float AddressHeight = 52.f;
constexpr float InfoHeight = 24.f;

std::string toStd(const sf::String& text)
{
    const auto bytes = text.toUtf8();
    return {bytes.begin(), bytes.end()};
}
} // namespace

DestinationDialog::DestinationDialog(const sf::Font& font)
    : m_font(font)
    , m_panel(font, {})
    , m_name(font, ui::utf8("Nom (facultatif)"))
    , m_designation(font, ui::utf8("Automatique si vide (ex. P3X-774)"))
    , m_addressDisplay(font)
    , m_keyboard(font)
    , m_saveButton(font, ui::utf8("ENREGISTRER"), ui::Button::Style::Accent)
    , m_cancelButton(font, ui::utf8("ANNULER"))
{
    m_name.setMaxLength(32);
    m_designation.setMaxLength(16);
    m_saveButton.setOnClick([this] { save(); });
    m_cancelButton.setOnClick([this] { close(); });
    m_keyboard.setOnGlyph([this](int glyph) { appendGlyph(glyph); });
    m_keyboard.setOnErase([this] {
        if (!m_address.empty())
            m_address.pop_back();
        setAddress(m_address);
    });
    m_keyboard.setOnClear([this] { setAddress({}); });
    layout();
}

void DestinationDialog::layout()
{
    const sf::Vector2f origin = (Application::LogicalSize - DialogSize) / 2.f;
    m_panel.setBounds({origin, DialogSize});
    const auto area = m_panel.contentArea();

    // Name and designation side by side, then the address and its keyboard.
    const float columnWidth = (area.size.x - Gap) / 2.f;
    float y = area.position.y + LabelHeight;
    m_name.setBounds({{area.position.x, y}, {columnWidth, FieldHeight}});
    m_designation.setBounds({{area.position.x + columnWidth + Gap, y}, {columnWidth, FieldHeight}});
    y += FieldHeight + Gap + LabelHeight;
    m_addressDisplay.setBounds({{area.position.x, y}, {area.size.x, AddressHeight}});
    y += AddressHeight + Gap;

    const float keyboardBottom = area.position.y + area.size.y - ButtonHeight - Gap - InfoHeight - Gap;
    m_keyboard.setBounds({{area.position.x, y}, {area.size.x, keyboardBottom - y}});

    const float buttonWidth = (area.size.x - Gap) / 2.f;
    const float buttonsY = area.position.y + area.size.y - ButtonHeight;
    m_saveButton.setBounds({{area.position.x, buttonsY}, {buttonWidth, ButtonHeight}});
    m_cancelButton.setBounds({{area.position.x + buttonWidth + Gap, buttonsY}, {buttonWidth, ButtonHeight}});
}

void DestinationDialog::open(const std::string& title, const dial::Destination& initial)
{
    m_panel.setTitle(ui::utf8(title));
    m_name.setText(ui::utf8(initial.name));
    m_designation.setText(ui::utf8(initial.designation));
    setAddress(initial.address);
    m_name.setFocused(true);
    m_designation.setFocused(false);
    m_open = true;
}

void DestinationDialog::setAddress(dial::Address address)
{
    m_address = std::move(address);
    m_addressDisplay.setAddress(m_address);
    m_addressDisplay.setError(false);
    m_keyboard.setAddress(m_address);
    m_error.clear();
}

void DestinationDialog::appendGlyph(int glyph)
{
    if (const auto error = dial::checkAppend(m_address, glyph); error != dial::AddressError::None) {
        m_error = ui::utf8(dial::describe(error));
        m_addressDisplay.setError(true);
        return;
    }
    m_address.push_back(glyph);
    setAddress(m_address);
}

void DestinationDialog::save()
{
    const dial::Destination entry{toStd(m_name.text()), toStd(m_designation.text()), m_address};
    const std::string error = m_onSave ? m_onSave(entry) : std::string{};
    if (error.empty())
        close();
    else
        m_error = ui::utf8(error);
}

void DestinationDialog::handleEvent(const sf::Event& event)
{
    if (!m_open)
        return;

    if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        switch (key->code) {
        case sf::Keyboard::Key::Tab: {
            const bool toDesignation = m_name.isFocused();
            m_name.setFocused(!toDesignation);
            m_designation.setFocused(toDesignation);
            return;
        }
        case sf::Keyboard::Key::Enter:
            save();
            return;
        case sf::Keyboard::Key::Escape:
            close();
            return;
        default:
            break;
        }
    }

    m_name.handleEvent(event);
    m_designation.handleEvent(event);
    m_keyboard.handleEvent(event);
    m_saveButton.handleEvent(event);
    m_cancelButton.handleEvent(event);
}

void DestinationDialog::update(float dt)
{
    m_name.update(dt);
    m_designation.update(dt);
}

void DestinationDialog::draw(sf::RenderTarget& target) const
{
    if (!m_open)
        return;

    sf::RectangleShape dim(Application::LogicalSize);
    dim.setFillColor(sf::Color(0, 0, 0, 160));
    target.draw(dim);

    m_panel.draw(target);
    const auto area = m_panel.contentArea();
    auto label = [&](const sf::FloatRect& field, const char* text) {
        ui::drawText(target, m_font, ui::utf8(text), theme::FontSmall,
                     {field.position.x, field.position.y - LabelHeight / 2.f}, theme::TextDim);
    };
    label(m_name.bounds(), "NOM (facultatif)");
    label(m_designation.bounds(), "DÉSIGNATION (automatique si vide)");
    label(m_addressDisplay.bounds(), "ADRESSE (cliquez les glyphes, ORIGINE termine l'adresse)");

    m_name.draw(target);
    m_designation.draw(target);
    m_addressDisplay.draw(target);
    m_keyboard.draw(target);

    // Information line: the error if any, otherwise the hovered glyph's name.
    const float infoY = m_saveButton.bounds().position.y - Gap - InfoHeight / 2.f;
    if (!m_error.isEmpty()) {
        ui::drawText(target, m_font, ui::elide(m_font, m_error, theme::FontSmall, area.size.x), theme::FontSmall,
                     {area.position.x, infoY}, theme::Danger);
    } else if (const int glyph = m_keyboard.hoveredGlyph(); glyph >= 0) {
        ui::drawText(target, m_font, ui::utf8("GLYPHE : " + std::string(gate::glyphName(glyph))),
                     theme::FontSmall, {area.position.x, infoY}, theme::TextDim);
    }
    m_saveButton.draw(target);
    m_cancelButton.draw(target);
}

} // namespace sgc
