#include "core/SceneStack.hpp"

namespace sgc {

void SceneStack::push(std::unique_ptr<Scene> scene)
{
    m_pending.push_back({Op::Push, std::move(scene)});
}

void SceneStack::pop()
{
    m_pending.push_back({Op::Pop, nullptr});
}

void SceneStack::replace(std::unique_ptr<Scene> scene)
{
    pop();
    push(std::move(scene));
}

void SceneStack::clear()
{
    m_pending.push_back({Op::Clear, nullptr});
}

void SceneStack::applyPending()
{
    // Moving out first lets scene constructors/destructors request new changes.
    auto pending = std::move(m_pending);
    m_pending.clear();

    for (auto& change : pending) {
        switch (change.op) {
        case Op::Push:
            m_stack.push_back(std::move(change.scene));
            break;
        case Op::Pop:
            if (!m_stack.empty())
                m_stack.pop_back();
            break;
        case Op::Clear:
            m_stack.clear();
            break;
        }
    }
}

void SceneStack::handleEvent(const sf::Event& event)
{
    if (!m_stack.empty())
        m_stack.back()->handleEvent(event);
}

void SceneStack::update(float dt)
{
    if (!m_stack.empty())
        m_stack.back()->update(dt);
}

void SceneStack::draw(sf::RenderTarget& target) const
{
    if (m_stack.empty())
        return;

    // Find the lowest scene that must be drawn (first non-overlay from the top).
    std::size_t first = m_stack.size() - 1;
    while (first > 0 && m_stack[first]->isOverlay())
        --first;

    for (std::size_t i = first; i < m_stack.size(); ++i)
        m_stack[i]->draw(target);
}

} // namespace sgc
