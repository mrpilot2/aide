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
    m_states[id] = State{.place          = initial.place,
                         .visible        = false,
                         .size           = initial.size,
                         .removedFromBar = initial.removedFromBar,
                         .viewMode       = initial.viewMode};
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

void ToolWindowModel::remember(const std::string& id, State state)
{
    if (contains(id)) { return; }
    m_remembered[id] = state;
}

void ToolWindowModel::forget(const std::string& id)
{
    m_remembered.erase(id);
}

std::map<std::string, ToolWindowModel::State> ToolWindowModel::knownStates()
    const
{
    auto known = m_remembered;
    for (const auto& [id, state] : m_states) {
        known[id] = state;
    }
    return known;
}

void ToolWindowModel::setSize(const std::string& id, std::optional<int> size)
{
    if (const auto it = m_states.find(id); it != m_states.end()) {
        it->second.size = size;
    }
}

void ToolWindowModel::setRemovedFromBar(const std::string& id, bool removed)
{
    if (const auto it = m_states.find(id); it != m_states.end()) {
        it->second.removedFromBar = removed;
    }
}

void ToolWindowModel::setViewMode(const std::string& id,
                                  ToolWindowViewMode mode)
{
    if (const auto it = m_states.find(id); it != m_states.end()) {
        it->second.viewMode = mode;
    }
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

void ToolWindowModel::setPlace(const std::string& id, ToolWindowPlace place)
{
    if (const auto it = m_states.find(id); it != m_states.end()) {
        it->second.place = place;
    }
}

std::vector<std::string> ToolWindowModel::show(const std::string& id)
{
    const auto it = m_states.find(id);
    if (it == m_states.end()) { return {}; }

    std::vector<std::string> replaced;
    for (const auto& other : m_order) {
        if (other == id) { continue; }
        // m_order and m_states change together; skip rather than throw.
        const auto otherIt = m_states.find(other);
        if (otherIt == m_states.end()) { continue; }
        const auto& otherState = otherIt->second;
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
