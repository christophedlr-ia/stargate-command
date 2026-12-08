#pragma once

#include "core/Scene.hpp"

#include <memory>
#include <vector>

namespace sgc {

/// Stack of scenes. Changes requested during a frame are deferred and applied
/// by applyPending(), so a scene can safely push, pop or replace itself.
class SceneStack {
public:
    void push(std::unique_ptr<Scene> scene);
    void pop();
    void replace(std::unique_ptr<Scene> scene);
    void clear();

    void applyPending();

    void handleEvent(const sf::Event& event);
    void update(float dt);
    void draw(sf::RenderTarget& target) const;

    [[nodiscard]] bool empty() const { return m_stack.empty(); }

private:
    enum class Op { Push, Pop, Clear };
    struct Pending {
        Op op;
        std::unique_ptr<Scene> scene;
    };

    std::vector<std::unique_ptr<Scene>> m_stack;
    std::vector<Pending> m_pending;
};

} // namespace sgc
