#include "ui/GlyphKeyboard.hpp"

#include "ui/Draw.hpp"
#include "ui/Theme.hpp"

#include <algorithm>

namespace sgc::ui {

namespace {
// Row layout in key units: indent, glyph keys, then an optional wide key.
struct Row {
    float indent;
    int glyphs;
    int wideKey; // -1 for none
    float wideUnits;
};
constexpr Row Rows[] = {
    {0.f, 10, GlyphKeyboard::EraseKey, 1.5f},
    {0.25f, 10, GlyphKeyboard::ClearKey, 1.25f},
    {0.5f, 10, -1, 0.f},
    {0.75f, 8, gate::PointOfOrigin, 2.75f},
};
constexpr float RowUnits = 11.5f;
constexpr float KeyGap = 6.f;
constexpr float KeyChamfer = 6.f;
constexpr sf::Color KeyFill{10, 22, 40};
constexpr sf::Color UsedFill{120, 70, 14};
constexpr sf::Color UsedGlyph{255, 214, 150};
} // namespace

GlyphKeyboard::GlyphKeyboard(const sf::Font& font)
    : m_font(font)
{
}

void GlyphKeyboard::onBoundsChanged()
{
    m_keys.clear();
    const auto& b = bounds();
    const float unit = (b.size.x + KeyGap) / RowUnits;
    const float rowCount = static_cast<float>(std::size(Rows));
    const float keyHeight = (b.size.y - KeyGap * (rowCount - 1.f)) / rowCount;

    int glyph = 1; // the point of origin has its own wide key
    float y = b.position.y;
    for (const Row& row : Rows) {
        float x = b.position.x + row.indent * unit;
        for (int i = 0; i < row.glyphs; ++i, ++glyph) {
            m_keys.push_back({glyph, {{x, y}, {unit - KeyGap, keyHeight}}});
            x += unit;
        }
        if (row.wideKey >= 0)
            m_keys.push_back({row.wideKey, {{x, y}, {row.wideUnits * unit - KeyGap, keyHeight}}});
        y += keyHeight + KeyGap;
    }
}

int GlyphKeyboard::keyAt(sf::Vector2f point) const
{
    for (const Key& key : m_keys)
        if (key.rect.contains(point))
            return key.id;
    return -1;
}

bool GlyphKeyboard::isUsed(int glyph) const
{
    return std::ranges::find(m_address, glyph) != m_address.end();
}

bool GlyphKeyboard::handleEvent(const sf::Event& event)
{
    if (!isVisible() || !isEnabled())
        return false;

    if (const auto* move = event.getIf<sf::Event::MouseMoved>()) {
        m_hovered = keyAt(sf::Vector2f(move->position));
        return false;
    }
    if (const auto* press = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (press->button != sf::Mouse::Button::Left)
            return false;
        m_pressed = keyAt(sf::Vector2f(press->position));
        return m_pressed >= 0;
    }
    if (const auto* release = event.getIf<sf::Event::MouseButtonReleased>()) {
        if (release->button != sf::Mouse::Button::Left || m_pressed < 0)
            return false;
        const int key = m_pressed;
        m_pressed = -1;
        if (keyAt(sf::Vector2f(release->position)) != key)
            return true;
        if (key == EraseKey) {
            if (m_onErase)
                m_onErase();
        } else if (key == ClearKey) {
            if (m_onClear)
                m_onClear();
        } else if (m_onGlyph) {
            m_onGlyph(key);
        }
        return true;
    }
    return false;
}

void GlyphKeyboard::draw(sf::RenderTarget& target) const
{
    if (!isVisible())
        return;

    sf::VertexArray glyphs(sf::PrimitiveType::Triangles);
    for (const Key& key : m_keys) {
        const bool glyphKey = key.id < gate::GlyphCount;
        const bool used = glyphKey && isUsed(key.id);
        const bool hovered = key.id == m_hovered;

        sf::Color fill = used ? UsedFill : KeyFill;
        if (key.id == m_pressed && hovered)
            fill = theme::ButtonPressed;
        else if (hovered && !used)
            fill = theme::ButtonHover;
        const sf::Color outline = key.id == gate::PointOfOrigin ? theme::Accent
                                  : hovered                     ? theme::FrameFocus
                                                                : theme::FrameDim;
        drawFrame(target, key.rect, fill, outline, KeyChamfer, theme::FrameThickness * 0.75f);

        const sf::Color ink = used ? UsedGlyph : theme::Text;
        const float half = std::min(key.rect.size.x, key.rect.size.y) * 0.34f;
        if (key.id == gate::PointOfOrigin) {
            const sf::Vector2f glyphCenter{key.rect.position.x + key.rect.size.y * 0.55f,
                                           key.rect.getCenter().y};
            gate::appendGlyph(glyphs, key.id, glyphCenter, half, 0.f, 2.f, ink);
            drawText(target, m_font, utf8("ORIGINE"), theme::FontSmall,
                     {glyphCenter.x + half + 12.f, glyphCenter.y}, used ? UsedGlyph : theme::Accent);
        } else if (glyphKey) {
            gate::appendGlyph(glyphs, key.id, key.rect.getCenter(), half, 0.f, 2.f, ink);
        } else {
            const char* label = key.id == EraseKey ? "RETOUR" : "VIDER";
            drawText(target, m_font, utf8(label), theme::FontSmall, key.rect.getCenter(), theme::Text,
                     Align::Center);
        }
    }
    target.draw(glyphs);
}

} // namespace sgc::ui
