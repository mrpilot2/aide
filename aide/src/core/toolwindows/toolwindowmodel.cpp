#include "toolwindowmodel.hpp"

#include <vector>

using aide::core::ToolWindowModel;

ToolWindowModel::State ToolWindowModel::add(const std::string& id,
                                            State defaults)
{
    State initial = defaults;
    if (const auto it = m_remembered.find(id); it != m_remembered.end()) {
        initial = it->second;
        m_remembered.erase(it);
    }

    m_order.push_back(id);
    m_states[id] = State{.place = initial.place, .visible = false};
    return initial;
}

void ToolWindowModel::remove(const std::string& id)
{
    const auto it = m_states.find(id);
    if (it == m_states.end()) { return; }

    m_remembered[id] = it->second;
    m_states.erase(it);
    std::erase(m_order, id);
    if (m_active == id) { m_active.reset(); }
}

bool ToolWindowModel::contains(const std::string& id) const
{
    return m_states.contains(id);
}

const std::vector<std::string>& ToolWindowModel::ids() const
{
    return m_order;
}

std::optional<ToolWindowModel::State> ToolWindowModel::state(
    const std::string& id) const
{
    if (const auto it = m_states.find(id); it != m_states.end()) {
        return it->second;
    }
    return {};
}

std::vector<std::string> ToolWindowModel::show(const std::string& id)
{
    const auto it = m_states.find(id);
    if (it == m_states.end()) { return {}; }

    std::vector<std::string> replaced;
    for (const auto& other : m_order) {
        if (other == id) { continue; }
        const auto& otherState = m_states.at(other);
        if (otherState.visible && otherState.place == it->second.place) {
            replaced.push_back(other);
        }
    }
    for (const auto& other : replaced) {
        hide(other);
    }

    it->second.visible = true;
    return replaced;
}

bool ToolWindowModel::hide(const std::string& id)
{
    const auto it = m_states.find(id);
    if (it == m_states.end() || !it->second.visible) { return false; }

    it->second.visible = false;
    if (m_active == id) { m_active.reset(); }
    return true;
}

std::vector<std::string> ToolWindowModel::move(const std::string& id,
                                               ToolWindowPlace place)
{
    const auto it = m_states.find(id);
    if (it == m_states.end()) { return {}; }

    it->second.place = place;
    if (!it->second.visible) { return {}; }
    // Showing it again at the new place hides whoever is visible there.
    it->second.visible = false;
    return show(id);
}

const std::optional<std::string>& ToolWindowModel::active() const
{
    return m_active;
}

bool ToolWindowModel::setActive(const std::string& id)
{
    const auto it = m_states.find(id);
    if (it == m_states.end() || !it->second.visible || m_active == id) {
        return false;
    }
    m_active = id;
    return true;
}
