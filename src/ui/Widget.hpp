#pragma once

#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Window/Event.hpp>

namespace sgc::ui {

/// Base class of every UI element. Event mouse positions are logical coordinates.
class Widget {
public:
    virtual ~Widget() = default;

    /// Returns true when the widget consumed the event.
    virtual bool handleEvent(const sf::Event& /*event*/) { return false; }
    virtual void update(float /*dt*/) {}
    virtual void draw(sf::RenderTarget& target) const = 0;

    void setBounds(const sf::FloatRect& bounds)
    {
        m_bounds = bounds;
        onBoundsChanged();
    }
    [[nodiscard]] const sf::FloatRect& bounds() const { return m_bounds; }

    void setEnabled(bool enabled) { m_enabled = enabled; }
    [[nodiscard]] bool isEnabled() const { return m_enabled; }

    void setVisible(bool visible) { m_visible = visible; }
    [[nodiscard]] bool isVisible() const { return m_visible; }

    [[nodiscard]] bool isFocused() const { return m_focused; }
    void setFocused(bool focused) { m_focused = focused; }

    [[nodiscard]] bool contains(sf::Vector2i point) const
    {
        return m_bounds.contains(sf::Vector2f(point));
    }

protected:
    virtual void onBoundsChanged() {}

private:
    sf::FloatRect m_bounds;
    bool m_enabled = true;
    bool m_visible = true;
    bool m_focused = false;
};

} // namespace sgc::ui
