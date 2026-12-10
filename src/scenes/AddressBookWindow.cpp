#include "scenes/AddressBookWindow.hpp"

#include "core/Application.hpp"
#include "core/TextUtil.hpp"
#include "ui/Draw.hpp"
#include "ui/Theme.hpp"

#include <SFML/Graphics/RectangleShape.hpp>

#include <algorithm>
#include <iterator>

namespace sgc {

namespace {
constexpr sf::Vector2f WindowSize{940.f, 740.f};
constexpr float SearchHeight = 40.f;
constexpr float RowHeight = 75.f;
constexpr float InfoHeight = 24.f;
constexpr float ButtonHeight = 46.f;
constexpr float Gap = 12.f;
constexpr float DeleteConfirmDelay = 3.f;
} // namespace

AddressBookWindow::AddressBookWindow(const sf::Font& font, const dial::AddressBook& book)
    : m_font(font)
    , m_book(book)
    , m_panel(font, ui::utf8("RÉPERTOIRE DES ADRESSES"))
    , m_search(font, ui::utf8("Rechercher une destination..."))
    , m_list(font)
    , m_chooseButton(font, ui::utf8("COMPOSER"), ui::Button::Style::Accent)
    , m_addButton(font, ui::utf8("AJOUTER"))
    , m_editButton(font, ui::utf8("MODIFIER"))
    , m_deleteButton(font, ui::utf8("SUPPRIMER"), ui::Button::Style::Danger)
    , m_closeButton(font, ui::utf8("FERMER"))
{
    m_search.setMaxLength(32);
    m_search.setOnChange([this](const sf::String&) { rebuild(); });
    m_list.setRowHeight(RowHeight);
    m_list.setEmptyText(ui::utf8("Aucune destination"));
    m_list.setOnSelect([this](std::size_t) { selectionChanged(); });
    m_list.setOnActivate([this](std::size_t) { choose(); });
    m_chooseButton.setOnClick([this] { choose(); });
    m_addButton.setOnClick([this] {
        m_search.setText({}); // the new entry must be listed
        if (m_onAdd)
            m_onAdd();
    });
    m_editButton.setOnClick([this] {
        if (const auto entry = selectedEntry(); entry && m_onEdit)
            m_onEdit(*entry);
    });
    m_deleteButton.setOnClick([this] { requestDelete(); });
    m_closeButton.setOnClick([this] { close(); });
    layout();
}

void AddressBookWindow::layout()
{
    const sf::Vector2f origin = (Application::LogicalSize - WindowSize) / 2.f;
    m_panel.setBounds({origin, WindowSize});
    const auto area = m_panel.contentArea();

    const float buttonsY = area.position.y + area.size.y - ButtonHeight;
    const float listY = area.position.y + SearchHeight + Gap;
    m_search.setBounds({area.position, {area.size.x, SearchHeight}});
    m_list.setBounds({{area.position.x, listY}, {area.size.x, buttonsY - InfoHeight - 2.f * Gap - listY}});

    ui::Button* buttons[] = {&m_chooseButton, &m_addButton, &m_editButton, &m_deleteButton, &m_closeButton};
    const auto count = static_cast<float>(std::size(buttons));
    const float width = (area.size.x - (count - 1.f) * Gap) / count;
    float x = area.position.x;
    for (auto* button : buttons) {
        button->setBounds({{x, buttonsY}, {width, ButtonHeight}});
        x += width + Gap;
    }
}

void AddressBookWindow::open()
{
    m_open = true;
    m_search.setText({}); // rebuilds the list
    m_search.setFocused(true);
    m_list.setFocused(true);
    selectionChanged();
}

std::optional<std::size_t> AddressBookWindow::selectedEntry() const
{
    const auto row = m_list.selected();
    if (!row || *row >= m_filtered.size())
        return std::nullopt;
    return m_filtered[*row];
}

void AddressBookWindow::rebuild()
{
    refresh(selectedEntry());
}

void AddressBookWindow::refresh(std::optional<std::size_t> selected)
{
    const auto& all = m_book.entries();
    const std::u32string query = foldForSearch(m_search.text());
    m_filtered.clear();
    for (std::size_t i = 0; i < all.size(); ++i)
        if (query.empty() || containsFolded(all[i].name, query) || containsFolded(all[i].designation, query))
            m_filtered.push_back(i);

    std::vector<ui::ListBox::Item> items;
    for (const std::size_t i : m_filtered) {
        const auto& entry = all[i];
        // The designation is the default name: no need to show it twice.
        items.push_back({ui::utf8(entry.displayName()), ui::utf8(entry.name.empty() ? "" : entry.designation),
                         entry.address});
    }
    m_list.setItems(std::move(items));

    // The selection follows the destination, not the row (#28). Otherwise the
    // first row is selected so that Enter always has a target.
    std::optional<std::size_t> row;
    if (!m_filtered.empty())
        row = 0;
    if (selected) {
        if (const auto it = std::ranges::find(m_filtered, *selected); it != m_filtered.end())
            row = static_cast<std::size_t>(it - m_filtered.begin());
    }
    m_list.setSelected(row);
    selectionChanged();
}

void AddressBookWindow::selectionChanged()
{
    m_deleteConfirm = 0.f;
    m_error.clear();
}

void AddressBookWindow::choose()
{
    const auto entry = selectedEntry();
    if (!entry)
        return;
    const std::string error = m_onChoose ? m_onChoose(*entry) : std::string{};
    if (error.empty())
        close();
    else
        m_error = ui::utf8(error);
}

void AddressBookWindow::requestDelete()
{
    const auto entry = selectedEntry();
    if (!entry)
        return;
    if (m_deleteConfirm <= 0.f) {
        m_deleteConfirm = DeleteConfirmDelay;
        return;
    }
    m_deleteConfirm = 0.f;
    if (m_onDelete)
        m_onDelete(*entry);
}

void AddressBookWindow::handleEvent(const sf::Event& event)
{
    if (!m_open)
        return;

    if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        switch (key->code) {
        case sf::Keyboard::Key::Escape:
            close();
            return;
        case sf::Keyboard::Key::Up:
        case sf::Keyboard::Key::Down:
        case sf::Keyboard::Key::PageUp:
        case sf::Keyboard::Key::PageDown:
        case sf::Keyboard::Key::Enter:
            m_list.handleEvent(event);
            return;
        default:
            m_search.handleEvent(event);
            return;
        }
    }

    m_search.handleEvent(event);
    m_list.handleEvent(event);
    m_chooseButton.handleEvent(event);
    m_addButton.handleEvent(event);
    m_editButton.handleEvent(event);
    m_deleteButton.handleEvent(event);
    m_closeButton.handleEvent(event);

    // Clicks never take the keyboard away: typing always filters the list and
    // the arrows always move the selection.
    m_search.setFocused(true);
    m_list.setFocused(true);
}

void AddressBookWindow::update(float dt)
{
    if (!m_open)
        return;
    m_search.update(dt);
    m_deleteConfirm = std::max(0.f, m_deleteConfirm - dt);
    m_deleteButton.setLabel(ui::utf8(m_deleteConfirm > 0.f ? "CONFIRMER" : "SUPPRIMER"));
    const bool hasSelection = selectedEntry().has_value();
    m_chooseButton.setEnabled(hasSelection);
    m_editButton.setEnabled(hasSelection);
    m_deleteButton.setEnabled(hasSelection);
}

void AddressBookWindow::draw(sf::RenderTarget& target) const
{
    if (!m_open)
        return;

    sf::RectangleShape dim(Application::LogicalSize);
    dim.setFillColor(sf::Color(0, 0, 0, 160));
    target.draw(dim);

    m_panel.draw(target);
    m_search.draw(target);
    m_list.draw(target);

    const auto area = m_panel.contentArea();
    const float infoY = m_chooseButton.bounds().position.y - Gap - InfoHeight / 2.f;
    sf::String info = ui::utf8("Lettres : rechercher   Flèches : parcourir   Entrée, double-clic : préparer le DHD   Échap : fermer");
    sf::Color color = theme::TextDim;
    if (!m_error.isEmpty()) {
        info = m_error;
        color = theme::Danger;
    } else if (const auto entry = selectedEntry(); entry && m_deleteConfirm > 0.f) {
        info = ui::utf8("Cliquer sur CONFIRMER pour supprimer " + m_book.at(*entry).displayName());
        color = theme::Warning;
    }
    ui::drawText(target, m_font, ui::elide(m_font, info, theme::FontSmall, area.size.x), theme::FontSmall,
                 {area.position.x, infoY}, color);

    m_chooseButton.draw(target);
    m_addButton.draw(target);
    m_editButton.draw(target);
    m_deleteButton.draw(target);
    m_closeButton.draw(target);
}

} // namespace sgc
