#include "ui/AddressDisplay.hpp"

#include "gate/Glyphs.hpp"
#include "gfx/Mesh.hpp"
#include "ui/Draw.hpp"
#include "ui/Theme.hpp"

#include <SFML/Graphics/VertexArray.hpp>

#include <algorithm>
#include <string>

namespace sgc::ui {

namespace {
constexpr float CaptionWidth = 190.f;
constexpr float SlotGap = 8.f;
} // namespace

AddressDisplay::AddressDisplay(const sf::Font& font)
    : m_font(font)
{
}

void AddressDisplay::draw(sf::RenderTarget& target) const
{
    if (!isVisible())
        return;

    const auto& b = bounds();
    const float midY = b.position.y + b.size.y / 2.f;

    drawText(target, m_font, elide(m_font, m_caption, theme::FontSmall, CaptionWidth - 10.f),
             theme::FontSmall, {b.position.x, midY}, theme::TextDim);

    const auto slots = static_cast<float>(dial::MaxAddressLength);
    const float available = b.size.x - CaptionWidth;
    const float slot = std::min(b.size.y, (available - SlotGap * (slots - 1.f)) / slots);
    const float startX = b.position.x + CaptionWidth + (available - (slot * slots + SlotGap * (slots - 1.f))) / 2.f;

    sf::VertexArray glyphs(sf::PrimitiveType::Triangles);
    for (std::size_t i = 0; i < dial::MaxAddressLength; ++i) {
        const sf::FloatRect rect({startX + static_cast<float>(i) * (slot + SlotGap), midY - slot / 2.f},
                                 {slot, slot});
        const bool filled = i < m_address.size();
        const bool locked = i < m_locked;

        sf::Color fill = theme::FieldFill;
        sf::Color outline = theme::FrameDim;
        if (m_error && filled) {
            outline = theme::Danger;
        } else if (locked) {
            fill = theme::AccentDim;
            outline = theme::Accent;
        } else if (filled) {
            outline = theme::Frame;
        }
        // The last three slots are only used by 8 and 9 symbol addresses.
        if (!filled && i >= dial::MinAddressLength)
            outline = theme::Grid;
        drawFrame(target, rect, fill, outline, 6.f, 1.5f);

        if (filled) {
            const sf::Color color = m_error && !locked ? theme::Danger : theme::Text;
            gate::appendGlyph(glyphs, m_address[i], rect.getCenter(), slot * 0.33f, 0.f, slot * 0.045f,
                              color);
        } else {
            drawText(target, m_font, std::to_string(i + 1), theme::FontSmall, rect.getCenter(),
                     theme::TextDisabled, Align::Center);
        }
    }
    target.draw(glyphs);
}

} // namespace sgc::ui
