#pragma once

#include "dial/Address.hpp"
#include "ui/Widget.hpp"

#include <SFML/Graphics/Font.hpp>
#include <SFML/System/String.hpp>

#include <cstddef>

namespace sgc::ui {

/// Row of nine slots showing the address being entered or dialed. Slots whose
/// chevron is locked are lit; a caption on the left names the address.
class AddressDisplay : public Widget {
public:
    explicit AddressDisplay(const sf::Font& font);

    void setAddress(dial::Address address) { m_address = std::move(address); }
    void setLockedCount(std::size_t count) { m_locked = count; }
    void setCaption(sf::String caption) { m_caption = std::move(caption); }
    /// Highlights the slots in red (rejected address).
    void setError(bool error) { m_error = error; }

    void draw(sf::RenderTarget& target) const override;

private:
    const sf::Font& m_font;
    dial::Address m_address;
    std::size_t m_locked = 0;
    sf::String m_caption;
    bool m_error = false;
};

} // namespace sgc::ui
