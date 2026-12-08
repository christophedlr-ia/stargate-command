#include "ui/DhdWidget.hpp"

#include "gfx/Mesh.hpp"
#include "ui/Theme.hpp"

#include <SFML/Graphics/RenderStates.hpp>
#include <SFML/Graphics/VertexArray.hpp>

#include <algorithm>
#include <cmath>

namespace sgc::ui {

using namespace gfx;

namespace {

constexpr int OuterKeys = 20;
constexpr int InnerKeys = gate::GlyphCount - OuterKeys; // 19

// Radii as fractions of the widget radius.
constexpr float BaseRadius = 1.f;
constexpr float OuterRingOuter = 0.95f;
constexpr float OuterRingInner = 0.62f;
constexpr float InnerRingOuter = 0.595f;
constexpr float InnerRingInner = 0.33f;
constexpr float DomeRadius = 0.29f;
constexpr float KeyGap = 0.012f; // radians removed on each side of a key

constexpr sf::Color Base{40, 44, 54};
constexpr sf::Color BaseRim{78, 84, 98};
constexpr sf::Color Key{58, 64, 78};
constexpr sf::Color KeyHover{80, 88, 106};
constexpr sf::Color KeyLit{235, 140, 40};
constexpr sf::Color GlyphOn{205, 210, 222};
constexpr sf::Color GlyphOnLit{70, 30, 8};
constexpr sf::Color DomeOff{70, 22, 14};
constexpr sf::Color DomeReady{170, 48, 24};
constexpr sf::Color DomeActive{255, 96, 36};
constexpr sf::Color DomeGlow{255, 80, 20, 200};
constexpr sf::Color KeyGlow{255, 130, 30, 150};

bool isOuter(int key)
{
    return key < OuterKeys;
}

} // namespace

DhdWidget::DhdWidget() = default;

void DhdWidget::setLit(int glyph, bool lit)
{
    if (glyph >= 0 && glyph < gate::GlyphCount)
        m_lit[static_cast<std::size_t>(glyph)] = lit;
}

float DhdWidget::radius() const
{
    return std::min(bounds().size.x, bounds().size.y) / 2.f;
}

DhdWidget::KeyShape DhdWidget::keyShape(int key) const
{
    const int count = isOuter(key) ? OuterKeys : InnerKeys;
    const int index = isOuter(key) ? key : key - OuterKeys;
    const float step = TwoPi / static_cast<float>(count);
    const float middle = static_cast<float>(index) * step;
    const float r = radius();
    if (isOuter(key))
        return {OuterRingInner * r, OuterRingOuter * r, middle - step / 2.f + KeyGap, middle + step / 2.f - KeyGap};
    return {InnerRingInner * r, InnerRingOuter * r, middle - step / 2.f + KeyGap, middle + step / 2.f - KeyGap};
}

int DhdWidget::keyAt(sf::Vector2i point) const
{
    const sf::Vector2f delta = sf::Vector2f(point) - center();
    const float distance = delta.length() / radius();
    float angle = std::atan2(delta.x, -delta.y);
    if (angle < 0.f)
        angle += TwoPi;

    if (distance <= DomeRadius)
        return CenterKey;
    if (distance >= InnerRingInner && distance <= InnerRingOuter) {
        const float step = TwoPi / static_cast<float>(InnerKeys);
        return OuterKeys + static_cast<int>(std::lround(angle / step)) % InnerKeys;
    }
    if (distance >= OuterRingInner && distance <= OuterRingOuter) {
        const float step = TwoPi / static_cast<float>(OuterKeys);
        return static_cast<int>(std::lround(angle / step)) % OuterKeys;
    }
    return -1;
}

int DhdWidget::nearestKey(int key, bool outerRing) const
{
    const KeyShape shape = keyShape(key);
    const float angle = (shape.start + shape.end) / 2.f;
    const int count = outerRing ? OuterKeys : InnerKeys;
    const float step = TwoPi / static_cast<float>(count);
    const int index = static_cast<int>(std::lround(angle / step)) % count;
    return outerRing ? index : OuterKeys + index;
}

void DhdWidget::activate(int key)
{
    if (key == CenterKey) {
        if (m_onDial)
            m_onDial();
    } else if (key >= 0 && m_onGlyph) {
        m_onGlyph(key);
    }
}

void DhdWidget::moveFocus(sf::Keyboard::Key code)
{
    const int key = m_focusKey;
    if (key == CenterKey) {
        if (code == sf::Keyboard::Key::Up)
            m_focusKey = OuterKeys; // top of the inner ring
        return;
    }

    const bool outer = isOuter(key);
    const int count = outer ? OuterKeys : InnerKeys;
    const int first = outer ? 0 : OuterKeys;
    const int index = key - first;

    switch (code) {
    case sf::Keyboard::Key::Left:
        m_focusKey = first + (index + count - 1) % count;
        break;
    case sf::Keyboard::Key::Right:
        m_focusKey = first + (index + 1) % count;
        break;
    case sf::Keyboard::Key::Up:
        if (!outer)
            m_focusKey = nearestKey(key, true);
        break;
    case sf::Keyboard::Key::Down:
        m_focusKey = outer ? nearestKey(key, false) : CenterKey;
        break;
    default:
        break;
    }
}

bool DhdWidget::handleEvent(const sf::Event& event)
{
    if (!isVisible() || !isEnabled()) {
        m_hovered = -1;
        return false;
    }

    if (const auto* e = event.getIf<sf::Event::MouseMoved>()) {
        m_hovered = keyAt(e->position);
        return false;
    }

    if (const auto* e = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (e->button != sf::Mouse::Button::Left)
            return false;
        const bool inside = (sf::Vector2f(e->position) - center()).length() <= radius();
        setFocused(inside);
        if (!inside)
            return false;
        const int key = keyAt(e->position);
        if (key >= 0) {
            m_focusKey = key;
            activate(key);
        }
        return true;
    }

    if (const auto* e = event.getIf<sf::Event::KeyPressed>()) {
        if (!isFocused())
            return false;
        switch (e->code) {
        case sf::Keyboard::Key::Left:
        case sf::Keyboard::Key::Right:
        case sf::Keyboard::Key::Up:
        case sf::Keyboard::Key::Down:
            moveFocus(e->code);
            return true;
        case sf::Keyboard::Key::Space:
            activate(m_focusKey);
            return true;
        case sf::Keyboard::Key::Enter:
            activate(CenterKey);
            return true;
        case sf::Keyboard::Key::Backspace:
            if (m_onErase)
                m_onErase();
            return true;
        case sf::Keyboard::Key::Escape:
            if (m_onAbort)
                m_onAbort();
            return true;
        default:
            return false;
        }
    }
    return false;
}

void DhdWidget::update(float dt)
{
    m_time += dt;
}

void DhdWidget::draw(sf::RenderTarget& target) const
{
    if (!isVisible())
        return;

    const sf::Vector2f c = center();
    const float r = radius();

    sf::VertexArray mesh(sf::PrimitiveType::Triangles);
    sf::VertexArray glows(sf::PrimitiveType::Triangles);

    // Console base.
    appendDisc(mesh, c, BaseRadius * r, Base, 96);
    appendRing(mesh, c, (BaseRadius - 0.025f) * r, BaseRadius * r, 96, [](float a, bool outer) {
        const float l = std::cos(a - toRadians(-45.f));
        return shade(BaseRim, outer ? 1.f + 0.4f * l : 0.9f);
    });
    appendRing(mesh, c, DomeRadius * r, (DomeRadius + 0.02f) * r, 64, shade(BaseRim, 0.8f));

    // Glyph keys.
    for (int key = 0; key < gate::GlyphCount; ++key) {
        const KeyShape shape = keyShape(key);
        const bool lit = m_lit[static_cast<std::size_t>(key)];
        const bool hovered = m_hovered == key && isEnabled();

        sf::Color fill = lit ? KeyLit : (hovered ? KeyHover : Key);
        appendSector(mesh, c, shape.inner, shape.outer, shape.start, shape.end, fill);
        // Bevel: lighter outer edge.
        appendSector(mesh, c, shape.outer - r * 0.012f, shape.outer, shape.start, shape.end,
                     shade(fill, 1.3f), 6);

        const float middle = (shape.start + shape.end) / 2.f;
        const float glyphRadius = (shape.inner + shape.outer) / 2.f;
        const float glyphSize = std::min(shape.outer - shape.inner,
                                         glyphRadius * (shape.end - shape.start))
                                * 0.34f;
        gate::appendGlyph(mesh, key, polar(c, middle, glyphRadius), glyphSize, middle, r * 0.011f,
                          lit ? GlyphOnLit : GlyphOn);
        if (lit)
            appendGlow(glows, polar(c, middle, glyphRadius), glyphSize * 2.4f, KeyGlow, 20);

        if (isFocused() && m_focusKey == key)
            appendSectorOutline(mesh, c, shape.inner, shape.outer, shape.start, shape.end, 2.f,
                                theme::FrameFocus);
    }

    // Central dial button.
    sf::Color dome = m_dialReady ? DomeReady : DomeOff;
    float glow = m_dialReady ? 0.35f : 0.f;
    if (m_dialActive) {
        const float pulse = 0.5f + 0.5f * std::sin(m_time * 4.f);
        dome = lerp(DomeReady, DomeActive, pulse);
        glow = 0.5f + 0.4f * pulse;
    }
    if (m_hovered == CenterKey && isEnabled())
        dome = shade(dome, 1.25f);
    appendDisc(mesh, c, DomeRadius * r, dome, 64);
    // Highlight on the dome, offset towards the light.
    appendGlow(mesh, c + sf::Vector2f(-0.08f, -0.08f) * r, DomeRadius * 0.7f * r,
               withAlpha(sf::Color(255, 200, 170), m_dialReady || m_dialActive ? 0.35f : 0.12f), 32);
    if (glow > 0.f)
        appendGlow(glows, c, DomeRadius * 1.8f * r, withAlpha(DomeGlow, glow), 48);
    if (isFocused() && m_focusKey == CenterKey)
        appendRing(mesh, c, DomeRadius * r - 2.f, DomeRadius * r, 48, theme::FrameFocus);

    target.draw(mesh);
    target.draw(glows, sf::RenderStates(sf::BlendAdd));
}

} // namespace sgc::ui
