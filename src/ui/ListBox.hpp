#pragma once

#include "ui/Widget.hpp"

#include <SFML/Graphics/Font.hpp>
#include <SFML/System/Clock.hpp>
#include <SFML/System/String.hpp>

#include <cstddef>
#include <functional>
#include <optional>
#include <vector>

namespace sgc::ui {

/// Scrollable list of rows with a main label and an optional right-aligned detail,
/// under a line of gate glyphs when the item has some.
/// Scrolls by whole rows, with the mouse wheel or the keyboard when focused.
class ListBox : public Widget {
public:
    struct Item {
        sf::String label;
        sf::String detail;
        std::vector<int> glyphs{};
    };

    explicit ListBox(const sf::Font& font);

    void setItems(std::vector<Item> items);
    [[nodiscard]] const std::vector<Item>& items() const { return m_items; }

    void setSelected(std::optional<std::size_t> index);
    [[nodiscard]] std::optional<std::size_t> selected() const { return m_selected; }

    /// Called when the selection changes (click or keyboard).
    void setOnSelect(std::function<void(std::size_t)> callback) { m_onSelect = std::move(callback); }
    /// Called on double click or Enter.
    void setOnActivate(std::function<void(std::size_t)> callback) { m_onActivate = std::move(callback); }

    /// Rows showing glyphs need about 75 pixels.
    void setRowHeight(float height) { m_rowHeight = height; }
    void setEmptyText(sf::String text) { m_emptyText = std::move(text); }

    bool handleEvent(const sf::Event& event) override;
    void draw(sf::RenderTarget& target) const override;

private:
    static constexpr float ScrollbarWidth = 6.f;

    [[nodiscard]] std::size_t visibleRows() const;
    [[nodiscard]] std::size_t maxScroll() const;
    [[nodiscard]] std::optional<std::size_t> rowAt(sf::Vector2i point) const;
    void select(std::size_t index, bool notify);
    void ensureVisible(std::size_t index);
    void scrollBy(int rows);

    const sf::Font& m_font;
    std::vector<Item> m_items;
    std::optional<std::size_t> m_selected;
    std::optional<std::size_t> m_hovered;
    std::size_t m_scroll = 0;
    sf::String m_emptyText;
    float m_rowHeight = 32.f;

    std::function<void(std::size_t)> m_onSelect;
    std::function<void(std::size_t)> m_onActivate;

    sf::Clock m_clickClock;
    std::optional<std::size_t> m_lastClicked;
};

} // namespace sgc::ui
