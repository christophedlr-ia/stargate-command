#pragma once

#include "core/EventLog.hpp"
#include "ui/Button.hpp"
#include "ui/Panel.hpp"

#include <array>
#include <functional>
#include <vector>

namespace sgc {

/// Side panel of the event log: scrolling list, level filters and export.
class JournalPanel {
public:
    /// Called with the entries shown when EXPORTER is clicked.
    using ExportHandler = std::function<void(const std::vector<const EventLog::Entry*>&)>;

    JournalPanel(const sf::Font& font, const EventLog& log);

    void setBounds(const sf::FloatRect& bounds);
    void setOnExport(ExportHandler handler) { m_onExport = std::move(handler); }
    void handleEvent(const sf::Event& event);
    void update(float dt);
    void draw(sf::RenderTarget& target) const;

private:
    void refresh();
    [[nodiscard]] std::size_t visibleRows() const;
    [[nodiscard]] std::size_t maxScroll() const;

    const sf::Font& m_font;
    const EventLog& m_log;
    ui::Panel m_panel;
    std::array<ui::Button, 4> m_filterButtons;
    std::array<bool, 4> m_shown{true, true, true, true};
    ui::Button m_exportButton;
    sf::FloatRect m_listArea;
    std::vector<const EventLog::Entry*> m_filtered;
    std::size_t m_scroll = 0;   // rows hidden above the first visible one
    bool m_followTail = true;   // stick to the newest entries
    std::size_t m_revision = static_cast<std::size_t>(-1);
    ExportHandler m_onExport;
};

} // namespace sgc
