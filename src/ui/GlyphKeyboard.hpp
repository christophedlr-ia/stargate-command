#pragma once

#include "dial/Address.hpp"
#include "gate/Glyphs.hpp"
#include "ui/Widget.hpp"

#include <SFML/Graphics/Font.hpp>

#include <functional>
#include <vector>

namespace sgc::ui {

/// Computer keyboard whose letters were replaced by the 39 gate glyphs, used
/// to type an address with the mouse. Four staggered rows: glyphs 1 to 38,
/// a wide point of origin key that closes the address, plus erase keys.
class GlyphKeyboard : public Widget {
public:
    /// Key ids 0..38 are glyphs; the others are command keys.
    static constexpr int EraseKey = gate::GlyphCount;
    static constexpr int ClearKey = gate::GlyphCount + 1;

    explicit GlyphKeyboard(const sf::Font& font);

    void setOnGlyph(std::function<void(int)> callback) { m_onGlyph = std::move(callback); }
    void setOnErase(std::function<void()> callback) { m_onErase = std::move(callback); }
    void setOnClear(std::function<void()> callback) { m_onClear = std::move(callback); }

    /// Glyphs already in the address are shown lit.
    void setAddress(const dial::Address& address) { m_address = address; }
    /// Glyph under the mouse, or -1.
    [[nodiscard]] int hoveredGlyph() const { return m_hovered < gate::GlyphCount ? m_hovered : -1; }

    bool handleEvent(const sf::Event& event) override;
    void draw(sf::RenderTarget& target) const override;

protected:
    void onBoundsChanged() override;

private:
    struct Key {
        int id;
        sf::FloatRect rect;
    };

    [[nodiscard]] int keyAt(sf::Vector2f point) const;
    [[nodiscard]] bool isUsed(int glyph) const;

    const sf::Font& m_font;
    std::vector<Key> m_keys;
    dial::Address m_address;
    int m_hovered = -1;
    int m_pressed = -1;

    std::function<void(int)> m_onGlyph;
    std::function<void()> m_onErase;
    std::function<void()> m_onClear;
};

} // namespace sgc::ui
