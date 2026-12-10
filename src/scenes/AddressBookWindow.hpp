#pragma once

#include "dial/AddressBook.hpp"
#include "ui/Button.hpp"
#include "ui/ListBox.hpp"
#include "ui/Panel.hpp"
#include "ui/TextField.hpp"

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace sgc {

/// Modal window listing the known destinations: the glyphs of each address
/// with its name underneath. Arrows move the selection, Enter or a double
/// click chooses a destination, typing filters the list.
class AddressBookWindow {
public:
    /// Receives a book index. Returns an error message (UTF-8), or an empty
    /// string to accept the choice and close the window.
    using ChooseHandler = std::function<std::string(std::size_t)>;
    using EntryHandler = std::function<void(std::size_t)>;

    AddressBookWindow(const sf::Font& font, const dial::AddressBook& book);

    void open();
    void close() { m_open = false; }
    [[nodiscard]] bool isOpen() const { return m_open; }

    /// Rebuilds the list after a change of the book, selecting book entry
    /// `selected` if it matches the search text.
    void refresh(std::optional<std::size_t> selected);

    void setOnChoose(ChooseHandler handler) { m_onChoose = std::move(handler); }
    void setOnAdd(std::function<void()> handler) { m_onAdd = std::move(handler); }
    void setOnEdit(EntryHandler handler) { m_onEdit = std::move(handler); }
    void setOnDelete(EntryHandler handler) { m_onDelete = std::move(handler); }

    /// Consumes every event while open.
    void handleEvent(const sf::Event& event);
    void update(float dt);
    void draw(sf::RenderTarget& target) const;

private:
    void layout();
    void rebuild();
    /// Book index of the selected row.
    [[nodiscard]] std::optional<std::size_t> selectedEntry() const;
    void choose();
    void requestDelete();
    void selectionChanged();

    const sf::Font& m_font;
    const dial::AddressBook& m_book;
    ui::Panel m_panel;
    ui::TextField m_search;
    ui::ListBox m_list;
    ui::Button m_chooseButton;
    ui::Button m_addButton;
    ui::Button m_editButton;
    ui::Button m_deleteButton;
    ui::Button m_closeButton;

    std::vector<std::size_t> m_filtered; // book indices of the listed rows
    sf::String m_error;
    float m_deleteConfirm = 0.f; // > 0 while a second click confirms the deletion
    bool m_open = false;

    ChooseHandler m_onChoose;
    std::function<void()> m_onAdd;
    EntryHandler m_onEdit;
    EntryHandler m_onDelete;
};

} // namespace sgc
