#pragma once

#include "gate/Glyphs.hpp"
#include "ui/Widget.hpp"

#include <array>
#include <functional>

namespace sgc::ui {

/// Virtual dial home device: 39 glyph keys on two rings around the central
/// dial button. Works with the mouse, and with the keyboard once focused:
/// arrows move the selection, Space presses it, Enter dials, Backspace erases
/// the last symbol and Escape aborts.
class DhdWidget : public Widget {
public:
    /// Key indices 0..38 are glyphs, CenterKey is the dial button.
    static constexpr int CenterKey = gate::GlyphCount;

    DhdWidget();

    void setOnGlyph(std::function<void(int)> callback) { m_onGlyph = std::move(callback); }
    void setOnDial(std::function<void()> callback) { m_onDial = std::move(callback); }
    void setOnErase(std::function<void()> callback) { m_onErase = std::move(callback); }
    void setOnAbort(std::function<void()> callback) { m_onAbort = std::move(callback); }

    void setLit(int glyph, bool lit);
    void clearLit() { m_lit.fill(false); }
    /// The dial button glows when an address is ready, and pulses while active.
    void setDialReady(bool ready) { m_dialReady = ready; }
    void setDialActive(bool active) { m_dialActive = active; }

    bool handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& target) const override;

private:
    struct KeyShape {
        float inner;
        float outer;
        float start;
        float end;
    };

    [[nodiscard]] sf::Vector2f center() const { return bounds().getCenter(); }
    [[nodiscard]] float radius() const;
    [[nodiscard]] KeyShape keyShape(int key) const;
    [[nodiscard]] int keyAt(sf::Vector2i point) const;
    [[nodiscard]] int nearestKey(int key, bool outerRing) const;
    void activate(int key);
    void moveFocus(sf::Keyboard::Key code);

    std::array<bool, gate::GlyphCount> m_lit{};
    bool m_dialReady = false;
    bool m_dialActive = false;
    int m_hovered = -1;
    int m_focusKey = 0;
    float m_time = 0.f;

    std::function<void(int)> m_onGlyph;
    std::function<void()> m_onDial;
    std::function<void()> m_onErase;
    std::function<void()> m_onAbort;
};

} // namespace sgc::ui
