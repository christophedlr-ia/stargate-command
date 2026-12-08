#pragma once

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Window/Event.hpp>

namespace sgc {

class Application;

/// A screen of the application. Scenes live in the SceneStack; only the top
/// scene receives events and updates, but overlay scenes let the scenes below
/// them keep being drawn.
class Scene {
public:
    explicit Scene(Application& app) : m_app(app) {}
    virtual ~Scene() = default;

    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;

    /// Mouse positions in events are already expressed in logical coordinates.
    virtual void handleEvent(const sf::Event& event) = 0;
    virtual void update(float dt) = 0;
    virtual void draw(sf::RenderTarget& target) const = 0;

    /// When true, the scene below this one is drawn first.
    [[nodiscard]] virtual bool isOverlay() const { return false; }

protected:
    [[nodiscard]] Application& app() const { return m_app; }

private:
    Application& m_app;
};

} // namespace sgc
