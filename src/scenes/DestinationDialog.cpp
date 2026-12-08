#include "scenes/DestinationDialog.hpp"

#include "core/Application.hpp"
#include "ui/Draw.hpp"
#include "ui/Theme.hpp"

#include <SFML/Graphics/RectangleShape.hpp>

namespace sgc {

namespace {
constexpr sf::Vector2f DialogSize{680.f, 430.f};
constexpr float FieldHeight = 40.f;
constexpr float LabelHeight = 26.f;
constexpr float ButtonHeight = 46.f;
constexpr float Gap = 12.f;

std::string toStd(const sf::String& text)
{
    const auto bytes = text.toUtf8();
    return {bytes.begin(), bytes.end()};
}
} // namespace

DestinationDialog::DestinationDialog(const sf::Font& font)
    : m_font(font)
    , m_panel(font, {})
    , m_name(font, ui::utf8("Nom de la destination"))
    , m_designation(font, ui::utf8("Désignation (ex. P3X-774)"))
    , m_addressDisplay(font)
    , m_saveButton(font, ui::utf8("ENREGISTRER"), ui::Button::Style::Accent)
    , m_cancelButton(font, ui::utf8("ANNULER"))
{
    m_name.setMaxLength(32);
    m_designation.setMaxLength(16);
    m_saveButton.setOnClick([this] { save(); });
    m_cancelButton.setOnClick([this] { close(); });
    layout();
}

void DestinationDialog::layout()
{
    const sf::Vector2f origin = (Application::LogicalSize - DialogSize) / 2.f;
    m_panel.setBounds({origin, DialogSize});
    const auto area = m_panel.contentArea();

    float y = area.position.y + LabelHeight;
    m_name.setBounds({{area.position.x, y}, {area.size.x, FieldHeight}});
    y += FieldHeight + Gap + LabelHeight;
    m_designation.setBounds({{area.position.x, y}, {area.size.x, FieldHeight}});
    y += FieldHeight + Gap + LabelHeight;
    m_addressDisplay.setBounds({{area.position.x, y}, {area.size.x, 52.f}});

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
    m_address = initial.address;
    m_addressDisplay.setAddress(m_address);
    m_error.clear();
    m_name.setFocused(true);
    m_designation.setFocused(false);
    m_open = true;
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
                     {area.position.x, field.position.y - LabelHeight / 2.f}, theme::TextDim);
    };
    label(m_name.bounds(), "NOM");
    label(m_designation.bounds(), "DÉSIGNATION");
    label(m_addressDisplay.bounds(), "ADRESSE (saisie sur le DHD ou chargée depuis le répertoire)");

    m_name.draw(target);
    m_designation.draw(target);
    m_addressDisplay.draw(target);

    if (!m_error.isEmpty()) {
        const float y = m_saveButton.bounds().position.y - Gap - 10.f;
        ui::drawText(target, m_font, ui::elide(m_font, m_error, theme::FontSmall, area.size.x), theme::FontSmall,
                     {area.position.x, y}, theme::Danger);
    }
    m_saveButton.draw(target);
    m_cancelButton.draw(target);
}

} // namespace sgc
