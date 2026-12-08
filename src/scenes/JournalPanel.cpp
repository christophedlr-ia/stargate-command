#include "scenes/JournalPanel.hpp"

#include "ui/Draw.hpp"
#include "ui/Theme.hpp"

#include <SFML/Graphics/RectangleShape.hpp>

#include <algorithm>

namespace sgc {

namespace {
constexpr float ButtonHeight = 40.f;
constexpr float Gap = 8.f;
constexpr float RowHeight = 24.f;

using Level = EventLog::Level;

sf::Color levelColor(Level level)
{
    switch (level) {
    case Level::Success:
        return theme::Ok;
    case Level::Warning:
        return theme::Warning;
    case Level::Error:
        return theme::Danger;
    case Level::Info:
        break;
    }
    return theme::Text;
}
} // namespace

JournalPanel::JournalPanel(const sf::Font& font, const EventLog& log)
    : m_font(font)
    , m_log(log)
    , m_panel(font, ui::utf8("JOURNAL DES ÉVÉNEMENTS"))
    , m_filterButtons{ui::Button(font, ui::utf8("INFO"), ui::Button::Style::Accent),
                      ui::Button(font, ui::utf8("SUCCÈS"), ui::Button::Style::Accent),
                      ui::Button(font, ui::utf8("ALERTE"), ui::Button::Style::Accent),
                      ui::Button(font, ui::utf8("ERREUR"), ui::Button::Style::Accent)}
    , m_exportButton(font, ui::utf8("EXPORTER"))
{
    for (std::size_t i = 0; i < m_filterButtons.size(); ++i)
        m_filterButtons[i].setOnClick([this, i] {
            m_shown[i] = !m_shown[i];
            // Highlighted while the level is shown.
            m_filterButtons[i].setStyle(m_shown[i] ? ui::Button::Style::Accent : ui::Button::Style::Normal);
            m_revision = static_cast<std::size_t>(-1);
        });
    m_exportButton.setOnClick([this] {
        if (m_onExport)
            m_onExport(m_filtered);
    });
}

void JournalPanel::setBounds(const sf::FloatRect& bounds)
{
    m_panel.setBounds(bounds);
    const auto area = m_panel.contentArea();
    const float width = (area.size.x - 4.f * Gap) / 5.f;
    for (std::size_t i = 0; i < m_filterButtons.size(); ++i)
        m_filterButtons[i].setBounds(
            {{area.position.x + static_cast<float>(i) * (width + Gap), area.position.y}, {width, ButtonHeight}});
    m_exportButton.setBounds({{area.position.x + 4.f * (width + Gap), area.position.y}, {width, ButtonHeight}});
    m_listArea = {{area.position.x, area.position.y + ButtonHeight + Gap},
                  {area.size.x, area.size.y - ButtonHeight - Gap}};
}

std::size_t JournalPanel::visibleRows() const
{
    return static_cast<std::size_t>(std::max(1.f, (m_listArea.size.y - 8.f) / RowHeight));
}

std::size_t JournalPanel::maxScroll() const
{
    return m_filtered.size() > visibleRows() ? m_filtered.size() - visibleRows() : 0;
}

void JournalPanel::refresh()
{
    m_filtered.clear();
    for (const auto& entry : m_log.entries())
        if (m_shown[static_cast<std::size_t>(entry.level)])
            m_filtered.push_back(&entry);
    m_scroll = m_followTail ? maxScroll() : std::min(m_scroll, maxScroll());
    m_revision = m_log.revision();
}

void JournalPanel::handleEvent(const sf::Event& event)
{
    for (auto& button : m_filterButtons)
        button.handleEvent(event);
    m_exportButton.handleEvent(event);

    if (const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>()) {
        if (!m_listArea.contains({static_cast<float>(wheel->position.x), static_cast<float>(wheel->position.y)}))
            return;
        const int rows = wheel->delta > 0.f ? -3 : 3;
        const auto target = static_cast<long>(m_scroll) + rows;
        m_scroll = static_cast<std::size_t>(std::clamp(target, 0L, static_cast<long>(maxScroll())));
        m_followTail = m_scroll == maxScroll();
    }
}

void JournalPanel::update(float dt)
{
    if (m_revision != m_log.revision())
        refresh();
    for (auto& button : m_filterButtons)
        button.update(dt);
    m_exportButton.setEnabled(!m_filtered.empty());
    m_exportButton.update(dt);
}

void JournalPanel::draw(sf::RenderTarget& target) const
{
    m_panel.draw(target);
    for (const auto& button : m_filterButtons)
        button.draw(target);
    m_exportButton.draw(target);

    sf::RectangleShape frame(m_listArea.size);
    frame.setPosition(m_listArea.position);
    frame.setFillColor(theme::FieldFill);
    frame.setOutlineColor(theme::FrameDim);
    frame.setOutlineThickness(1.f);
    target.draw(frame);

    if (m_filtered.empty()) {
        ui::drawText(target, m_font, ui::utf8("Aucun événement"), theme::FontSmall, m_listArea.getCenter(),
                     theme::TextDim, ui::Align::Center);
        return;
    }

    constexpr float timeWidth = 84.f;
    constexpr float sourceWidth = 118.f;
    const float textX = m_listArea.position.x + 8.f + timeWidth + sourceWidth;
    const float textWidth = m_listArea.position.x + m_listArea.size.x - 8.f - textX;
    const std::size_t end = std::min(m_filtered.size(), m_scroll + visibleRows());
    float y = m_listArea.position.y + 4.f + RowHeight / 2.f;
    for (std::size_t i = m_scroll; i < end; ++i) {
        const auto& entry = *m_filtered[i];
        const float x = m_listArea.position.x + 8.f;
        ui::drawText(target, m_font, EventLog::formatTime(entry.time), theme::FontSmall, {x, y}, theme::TextDim);
        ui::drawText(target, m_font, ui::utf8(entry.source), theme::FontSmall, {x + timeWidth, y}, theme::Frame);
        ui::drawText(target, m_font, ui::elide(m_font, ui::utf8(entry.text), theme::FontSmall, textWidth),
                     theme::FontSmall, {textX, y}, levelColor(entry.level));
        y += RowHeight;
    }

    // Scroll indicator when not everything fits.
    if (maxScroll() > 0) {
        const float trackHeight = m_listArea.size.y - 8.f;
        const float thumb = std::max(20.f, trackHeight * static_cast<float>(visibleRows()) /
                                               static_cast<float>(m_filtered.size()));
        const float offset = (trackHeight - thumb) * static_cast<float>(m_scroll) / static_cast<float>(maxScroll());
        sf::RectangleShape bar({3.f, thumb});
        bar.setPosition({m_listArea.position.x + m_listArea.size.x - 5.f, m_listArea.position.y + 4.f + offset});
        bar.setFillColor(theme::Frame);
        target.draw(bar);
    }
}

} // namespace sgc
