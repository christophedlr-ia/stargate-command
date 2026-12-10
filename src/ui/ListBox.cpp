#include "ui/ListBox.hpp"

#include "gate/Glyphs.hpp"
#include "ui/Draw.hpp"
#include "ui/Theme.hpp"

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/VertexArray.hpp>
#include <SFML/System/Time.hpp>

#include <algorithm>

namespace sgc::ui {

namespace {
constexpr float DoubleClickDelay = 0.4f;
constexpr float LabelLine = 30.f; // height of the label under the glyphs
constexpr float Inner = 4.f; // gap between the frame and the rows
} // namespace

ListBox::ListBox(const sf::Font& font)
    : m_font(font)
{
}

void ListBox::setItems(std::vector<Item> items)
{
    m_items = std::move(items);
    m_hovered.reset();
    m_lastClicked.reset();
    if (m_selected && *m_selected >= m_items.size())
        m_selected.reset();
    m_scroll = std::min(m_scroll, maxScroll());
}

void ListBox::setSelected(std::optional<std::size_t> index)
{
    if (index && *index >= m_items.size())
        index.reset();
    m_selected = index;
    if (m_selected)
        ensureVisible(*m_selected);
}

std::size_t ListBox::visibleRows() const
{
    const float height = bounds().size.y - 2.f * Inner;
    return height > 0.f ? static_cast<std::size_t>(height / m_rowHeight) : 0;
}

std::size_t ListBox::maxScroll() const
{
    const std::size_t rows = visibleRows();
    return m_items.size() > rows ? m_items.size() - rows : 0;
}

std::optional<std::size_t> ListBox::rowAt(sf::Vector2i point) const
{
    if (!contains(point))
        return std::nullopt;
    const float y = static_cast<float>(point.y) - bounds().position.y - Inner;
    if (y < 0.f)
        return std::nullopt;
    const auto row = static_cast<std::size_t>(y / m_rowHeight);
    if (row >= visibleRows())
        return std::nullopt;
    const std::size_t index = m_scroll + row;
    if (index >= m_items.size())
        return std::nullopt;
    return index;
}

void ListBox::select(std::size_t index, bool notify)
{
    const bool changed = m_selected != index;
    m_selected = index;
    ensureVisible(index);
    if (changed && notify && m_onSelect)
        m_onSelect(index);
}

void ListBox::ensureVisible(std::size_t index)
{
    const std::size_t rows = std::max<std::size_t>(visibleRows(), 1);
    if (index < m_scroll)
        m_scroll = index;
    else if (index >= m_scroll + rows)
        m_scroll = index - rows + 1;
    m_scroll = std::min(m_scroll, maxScroll());
}

void ListBox::scrollBy(int rows)
{
    const auto current = static_cast<long long>(m_scroll);
    const auto target = std::clamp(current + rows, 0LL, static_cast<long long>(maxScroll()));
    m_scroll = static_cast<std::size_t>(target);
}

bool ListBox::handleEvent(const sf::Event& event)
{
    if (!isVisible() || !isEnabled())
        return false;

    if (const auto* e = event.getIf<sf::Event::MouseMoved>()) {
        m_hovered = rowAt(e->position);
        return false;
    }

    if (const auto* e = event.getIf<sf::Event::MouseWheelScrolled>()) {
        if (!contains(e->position))
            return false;
        scrollBy(e->delta > 0.f ? -1 : 1);
        m_hovered = rowAt(e->position);
        return true;
    }

    if (const auto* e = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (e->button != sf::Mouse::Button::Left)
            return false;
        setFocused(contains(e->position));
        if (!isFocused())
            return false;

        if (const auto row = rowAt(e->position)) {
            const bool doubleClick = m_lastClicked == row
                                     && m_clickClock.getElapsedTime().asSeconds() < DoubleClickDelay;
            select(*row, true);
            if (doubleClick) {
                m_lastClicked.reset();
                if (m_onActivate)
                    m_onActivate(*row);
            } else {
                m_lastClicked = row;
                m_clickClock.restart();
            }
        }
        return true;
    }

    if (const auto* e = event.getIf<sf::Event::KeyPressed>()) {
        if (!isFocused() || m_items.empty())
            return false;

        const std::size_t last = m_items.size() - 1;
        const std::size_t page = std::max<std::size_t>(visibleRows(), 1);
        const std::size_t current = m_selected.value_or(0);

        switch (e->code) {
        case sf::Keyboard::Key::Up:
            select(m_selected ? (current > 0 ? current - 1 : 0) : 0, true);
            return true;
        case sf::Keyboard::Key::Down:
            select(m_selected ? std::min(current + 1, last) : 0, true);
            return true;
        case sf::Keyboard::Key::PageUp:
            select(current > page ? current - page : 0, true);
            return true;
        case sf::Keyboard::Key::PageDown:
            select(std::min(current + page, last), true);
            return true;
        case sf::Keyboard::Key::Home:
            select(0, true);
            return true;
        case sf::Keyboard::Key::End:
            select(last, true);
            return true;
        case sf::Keyboard::Key::Enter:
            if (m_selected && m_onActivate)
                m_onActivate(*m_selected);
            return true;
        default:
            return false;
        }
    }
    return false;
}

void ListBox::draw(sf::RenderTarget& target) const
{
    if (!isVisible())
        return;

    const auto& b = bounds();
    drawFrame(target, b, theme::FieldFill, isFocused() ? theme::FrameFocus : theme::FrameDim, 0.f,
              1.f);

    if (m_items.empty()) {
        drawText(target, m_font, m_emptyText, theme::FontSmall, b.getCenter(), theme::TextDim,
                 Align::Center);
        return;
    }

    const bool hasScrollbar = maxScroll() > 0;
    const float rowWidth = b.size.x - 2.f * Inner - (hasScrollbar ? ScrollbarWidth + Inner : 0.f);
    const std::size_t end = std::min(m_items.size(), m_scroll + visibleRows());

    for (std::size_t i = m_scroll; i < end; ++i) {
        const float y = b.position.y + Inner + static_cast<float>(i - m_scroll) * m_rowHeight;
        const sf::FloatRect row({b.position.x + Inner, y}, {rowWidth, m_rowHeight - 2.f});

        const bool isSelected = m_selected == i;
        if (isSelected || m_hovered == i) {
            sf::RectangleShape bg(row.size);
            bg.setPosition(row.position);
            bg.setFillColor(isSelected ? theme::Selection : theme::Hover);
            target.draw(bg);
        }
        if (isSelected) {
            sf::RectangleShape mark({3.f, row.size.y});
            mark.setPosition(row.position);
            mark.setFillColor(theme::Accent);
            target.draw(mark);
        }

        const auto& item = m_items[i];
        float midY = row.getCenter().y;
        if (!item.glyphs.empty()) {
            const float bottom = row.position.y + row.size.y;
            midY = bottom - LabelLine / 2.f;
            const float line = row.size.y - LabelLine; // square cells, left-aligned
            sf::VertexArray glyphs(sf::PrimitiveType::Triangles);
            for (std::size_t g = 0; g < item.glyphs.size(); ++g) {
                const sf::Vector2f center{row.position.x + 12.f + line * (static_cast<float>(g) + 0.5f),
                                          row.position.y + line / 2.f};
                gate::appendGlyph(glyphs, item.glyphs[g], center, line * 0.36f, 0.f, line * 0.045f,
                                  isSelected ? theme::Accent : theme::Text);
            }
            target.draw(glyphs);
        }
        float detailWidth = 0.f;
        if (!item.detail.isEmpty()) {
            auto detail = makeText(m_font, item.detail, theme::FontSmall,
                                   {row.position.x + row.size.x - 8.f, midY},
                                   isSelected ? theme::Accent : theme::TextDim, Align::Right);
            detailWidth = detail.getLocalBounds().size.x + 16.f;
            target.draw(detail);
        }
        const float labelMax = row.size.x - 20.f - detailWidth;
        drawText(target, m_font, elide(m_font, item.label, theme::FontNormal, labelMax),
                 theme::FontNormal, {row.position.x + 12.f, midY},
                 theme::Text);
    }

    if (hasScrollbar) {
        const float trackHeight = b.size.y - 2.f * Inner;
        const float total = static_cast<float>(m_items.size());
        const float thumbHeight = std::max(20.f, trackHeight * static_cast<float>(visibleRows()) / total);
        const float thumbY = (trackHeight - thumbHeight) * static_cast<float>(m_scroll)
                             / static_cast<float>(maxScroll());

        sf::RectangleShape track({ScrollbarWidth, trackHeight});
        track.setPosition({b.position.x + b.size.x - Inner - ScrollbarWidth, b.position.y + Inner});
        track.setFillColor(theme::Grid);
        target.draw(track);

        sf::RectangleShape thumb({ScrollbarWidth, thumbHeight});
        thumb.setPosition({track.getPosition().x, track.getPosition().y + thumbY});
        thumb.setFillColor(theme::Frame);
        target.draw(thumb);
    }
}

} // namespace sgc::ui
