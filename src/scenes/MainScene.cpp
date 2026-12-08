#include "scenes/MainScene.hpp"

#include "core/Application.hpp"
#include "ui/Draw.hpp"
#include "ui/Theme.hpp"

#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/VertexArray.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>

namespace sgc {

namespace {

// Screen layout (logical coordinates, 1600x900).
constexpr float Margin = 20.f;
constexpr float HeaderBottom = 64.f;
constexpr float StatusHeight = 44.f;
constexpr float SideWidth = 580.f;
constexpr float CommandHeight = 222.f;
constexpr float ButtonHeight = 46.f;
constexpr float SearchHeight = 40.f;

std::string lowerAscii(std::string text)
{
    std::ranges::transform(text, text.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

std::string toStd(const sf::String& text)
{
    const auto bytes = text.toUtf8();
    return {bytes.begin(), bytes.end()};
}

} // namespace

MainScene::MainScene(Application& app)
    : Scene(app)
    , m_font(app.resources().font())
    , m_gatePanel(m_font, ui::utf8("PORTE DES ÉTOILES"))
    , m_commandPanel(m_font, ui::utf8("COMMANDES"))
    , m_destinationPanel(m_font, ui::utf8("DESTINATIONS"))
    , m_search(m_font, ui::utf8("Rechercher une destination..."))
    , m_destinations(m_font)
    , m_statusBar(m_font)
{
    // Placeholder data until the address book (F3) is implemented.
    m_allDestinations = {
        {"Abydos", "P2X-555"},  {"Chulak", "P3X-403"},    {"Dakara", "P5C-353"},
        {"Tollana", "P3X-562"}, {"Langara", "P2C-257"},   {"Cimmeria", "P3X-984"},
        {"Edora", "P5C-768"},   {"Heliopolis", "P8X-412"}, {"Kheb", "P4X-347"},
        {"Orban", "P2X-338"},   {"Vagon Brei", "P3X-439"}, {"Argos", "P3X-8596"},
        {"Juna", "P3X-866"},    {"Euronda", "P3X-367"},
    };

    addCommand("COMPOSER", ui::Button::Style::Accent, [this] { notAvailable("Composer", "F2"); });
    addCommand("RÉPERTOIRE", ui::Button::Style::Normal, [this] { notAvailable("Répertoire", "F3"); });
    addCommand("DIAGNOSTIC", ui::Button::Style::Normal, [this] { notAvailable("Diagnostic", "F5"); });
    addCommand("TÉLÉMÉTRIE", ui::Button::Style::Normal, [this] { notAvailable("Télémétrie", "F6"); });
    addCommand("PARAMÈTRES", ui::Button::Style::Normal, [this] { notAvailable("Paramètres", "F9"); });
    addCommand("QUITTER", ui::Button::Style::Danger, [this] { this->app().quit(); });

    m_search.setMaxLength(32);
    m_search.setOnChange([this](const sf::String&) { refreshDestinations(); });

    m_destinations.setEmptyText(ui::utf8("Aucune destination"));
    m_destinations.setOnSelect([this](std::size_t row) {
        const auto& d = m_allDestinations[m_filtered[row]];
        m_statusBar.setMessage(ui::utf8("Destination sélectionnée : " + d.name + " (" + d.designation + ")"));
    });
    m_destinations.setOnActivate([this](std::size_t row) {
        const auto& d = m_allDestinations[m_filtered[row]];
        m_statusBar.setMessage(
            ui::utf8("Numérotation automatique vers " + d.name + " indisponible (F3)"),
            ui::StatusBar::Level::Warning);
    });

    m_widgets.push_back(&m_search);
    m_widgets.push_back(&m_destinations);
    for (auto& button : m_commands)
        m_widgets.push_back(button.get());

    layout();
    refreshDestinations();
    m_statusBar.setState(ui::utf8("PORTE : AU REPOS"));
    m_statusBar.setMessage(ui::utf8("Système en ligne. Bienvenue au SGC."), ui::StatusBar::Level::Success);
}

void MainScene::addCommand(const std::string& label, ui::Button::Style style,
                           std::function<void()> action)
{
    auto button = std::make_unique<ui::Button>(m_font, ui::utf8(label), style);
    button->setOnClick(std::move(action));
    m_commands.push_back(std::move(button));
}

void MainScene::layout()
{
    const sf::Vector2f size = Application::LogicalSize;
    const float contentBottom = size.y - StatusHeight - Margin;
    const float sideX = size.x - Margin - SideWidth;

    m_gatePanel.setBounds({{Margin, HeaderBottom + Margin},
                           {sideX - 2.f * Margin, contentBottom - HeaderBottom - Margin}});

    m_commandPanel.setBounds({{sideX, HeaderBottom + Margin}, {SideWidth, CommandHeight}});
    const auto commandArea = m_commandPanel.contentArea();
    const float gap = 12.f;
    const float buttonWidth = (commandArea.size.x - gap) / 2.f;
    for (std::size_t i = 0; i < m_commands.size(); ++i) {
        const float column = static_cast<float>(i % 2);
        const float row = static_cast<float>(i / 2);
        m_commands[i]->setBounds({{commandArea.position.x + column * (buttonWidth + gap),
                                   commandArea.position.y + row * (ButtonHeight + gap)},
                                  {buttonWidth, ButtonHeight}});
    }

    const float destinationTop = HeaderBottom + Margin + CommandHeight + Margin;
    m_destinationPanel.setBounds({{sideX, destinationTop}, {SideWidth, contentBottom - destinationTop}});
    const auto listArea = m_destinationPanel.contentArea();
    m_search.setBounds({listArea.position, {listArea.size.x, SearchHeight}});
    m_destinations.setBounds({{listArea.position.x, listArea.position.y + SearchHeight + gap},
                              {listArea.size.x, listArea.size.y - SearchHeight - gap}});

    m_statusBar.setBounds({{0.f, size.y - StatusHeight}, {size.x, StatusHeight}});
}

void MainScene::refreshDestinations()
{
    const std::string query = lowerAscii(toStd(m_search.text()));

    m_filtered.clear();
    std::vector<ui::ListBox::Item> items;
    for (std::size_t i = 0; i < m_allDestinations.size(); ++i) {
        const auto& d = m_allDestinations[i];
        if (!query.empty() && lowerAscii(d.name).find(query) == std::string::npos
            && lowerAscii(d.designation).find(query) == std::string::npos)
            continue;
        m_filtered.push_back(i);
        items.push_back({ui::utf8(d.name), ui::utf8(d.designation)});
    }
    m_destinations.setItems(std::move(items));
}

void MainScene::notAvailable(const std::string& module, const std::string& feature)
{
    m_statusBar.setMessage(ui::utf8("Module « " + module + " » non disponible (" + feature + ")"),
                           ui::StatusBar::Level::Warning);
}

void MainScene::handleEvent(const sf::Event& event)
{
    // Clicks must reach every widget so they can update their focus.
    const bool broadcast = event.is<sf::Event::MouseButtonPressed>() || event.is<sf::Event::MouseMoved>()
                           || event.is<sf::Event::MouseButtonReleased>();
    for (auto* widget : m_widgets) {
        const bool consumed = widget->handleEvent(event);
        if (consumed && !broadcast)
            break;
    }
}

void MainScene::update(float dt)
{
    m_time += dt;
    for (auto* widget : m_widgets)
        widget->update(dt);
    m_statusBar.update(dt);
}

void MainScene::draw(sf::RenderTarget& target) const
{
    drawBackground(target);
    drawHeader(target);

    m_gatePanel.draw(target);
    drawGatePlaceholder(target);

    m_commandPanel.draw(target);
    m_destinationPanel.draw(target);
    for (const auto* widget : m_widgets)
        widget->draw(target);

    m_statusBar.draw(target);
}

void MainScene::drawBackground(sf::RenderTarget& target) const
{
    const sf::Vector2f size = Application::LogicalSize;

    sf::RectangleShape bg(size);
    bg.setFillColor(theme::Background);
    target.draw(bg);

    constexpr float step = 40.f;
    sf::VertexArray grid(sf::PrimitiveType::Lines);
    for (float x = 0.f; x <= size.x; x += step) {
        grid.append({{x, 0.f}, theme::Grid});
        grid.append({{x, size.y}, theme::Grid});
    }
    for (float y = 0.f; y <= size.y; y += step) {
        grid.append({{0.f, y}, theme::Grid});
        grid.append({{size.x, y}, theme::Grid});
    }
    target.draw(grid);
}

void MainScene::drawHeader(sf::RenderTarget& target) const
{
    const sf::Vector2f size = Application::LogicalSize;

    sf::RectangleShape bar({size.x, HeaderBottom});
    bar.setFillColor(theme::Panel);
    target.draw(bar);

    sf::RectangleShape line({size.x, theme::FrameThickness});
    line.setPosition({0.f, HeaderBottom - theme::FrameThickness});
    line.setFillColor(theme::Frame);
    target.draw(line);

    // Amber accent under the title.
    sf::RectangleShape accent({260.f, 3.f});
    accent.setPosition({Margin, HeaderBottom - 5.f});
    accent.setFillColor(theme::Accent);
    target.draw(accent);

    const float midY = HeaderBottom / 2.f;
    ui::drawText(target, m_font, "STARGATE COMMAND", theme::FontTitle, {Margin, midY}, theme::Accent);
    ui::drawText(target, m_font, ui::utf8("CONTRÔLE DE LA PORTE  //  v" SGC_VERSION), theme::FontNormal,
                 {size.x - Margin, midY}, theme::TextDim, ui::Align::Right);
}

void MainScene::drawGatePlaceholder(sf::RenderTarget& target) const
{
    const auto area = m_gatePanel.contentArea();
    const sf::Vector2f center = area.getCenter();
    const float radius = std::min(area.size.x, area.size.y) * 0.42f;

    // Reticle: concentric rings and cross-hair, waiting for the gate renderer (F1).
    for (const float factor : {1.f, 0.8f, 0.55f}) {
        sf::CircleShape ring(radius * factor, 120);
        ring.setOrigin({radius * factor, radius * factor});
        ring.setPosition(center);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineColor(theme::FrameDim);
        ring.setOutlineThickness(1.f);
        target.draw(ring);
    }

    sf::VertexArray cross(sf::PrimitiveType::Lines);
    cross.append({{center.x - radius * 1.1f, center.y}, theme::FrameDim});
    cross.append({{center.x + radius * 1.1f, center.y}, theme::FrameDim});
    cross.append({{center.x, center.y - radius * 1.1f}, theme::FrameDim});
    cross.append({{center.x, center.y + radius * 1.1f}, theme::FrameDim});
    target.draw(cross);

    // Rotating scan line to show the loop is alive.
    const float angle = m_time * 0.8f;
    sf::VertexArray scan(sf::PrimitiveType::Lines);
    scan.append({center, theme::Frame});
    scan.append({{center.x + std::cos(angle) * radius, center.y + std::sin(angle) * radius},
                 sf::Color(theme::Frame.r, theme::Frame.g, theme::Frame.b, 0)});
    target.draw(scan);

    const float pulse = 0.5f + 0.5f * std::sin(m_time * 2.f);
    sf::Color textColor = theme::Accent;
    textColor.a = static_cast<std::uint8_t>(120.f + 135.f * pulse);
    ui::drawText(target, m_font, ui::utf8("MODULE DE RENDU EN ATTENTE"), theme::FontLarge, center,
                 textColor, ui::Align::Center);
}

} // namespace sgc
