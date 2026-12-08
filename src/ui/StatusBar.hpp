#pragma once

#include "ui/Widget.hpp"

#include <SFML/Graphics/Font.hpp>
#include <SFML/System/String.hpp>

namespace sgc::ui {

/// Bottom bar showing the last status message and the local time.
class StatusBar : public Widget {
public:
    enum class Level { Info, Success, Warning, Error };

    explicit StatusBar(const sf::Font& font);

    void setMessage(sf::String message, Level level = Level::Info);
    /// Text shown in the middle (e.g. gate state).
    void setState(sf::String state) { m_state = std::move(state); }

    void update(float dt) override;
    void draw(sf::RenderTarget& target) const override;

private:
    const sf::Font& m_font;
    sf::String m_message;
    sf::String m_state;
    Level m_level = Level::Info;
    float m_flash = 0.f; // highlight fading after a new message
};

} // namespace sgc::ui
