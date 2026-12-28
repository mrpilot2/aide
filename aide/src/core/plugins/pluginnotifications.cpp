#include "pluginnotifications.hpp"

#include <algorithm>
#include <format>
#include <ranges>
#include <utility>

#include <aide/notificationmanagerinterface.hpp>

#include "contributiongate.hpp"

using aide::HierarchicalId;
using aide::Notification;
using aide::NotificationGroup;
using aide::NotificationId;
using aide::core::PluginNotifications;

PluginNotifications::PluginNotifications(const ContributionGate& gate,
                                         NotificationManagerInterface& manager)
    : m_gate{gate}
    , m_manager{manager}
{}

void PluginNotifications::removeAll()
{
    for (const auto& id : std::views::reverse(m_groups)) {
        m_manager.removeGroup(id);
    }
    m_groups.clear();
}

void PluginNotifications::registerGroup(NotificationGroup group)
{
    if (!m_gate.canContribute(group.id)) { return; }
    if (std::ranges::find(m_groups, group.id) == m_groups.end()) {
        m_groups.push_back(group.id);
    }
    m_manager.registerGroup(std::move(group));
}

bool PluginNotifications::removeGroup(const HierarchicalId& id)
{
    if (!m_gate.canRemove() || !isOwnGroup(id)) { return false; }
    std::erase(m_groups, id);
    return m_manager.removeGroup(id);
}

std::optional<NotificationGroup> PluginNotifications::group(
    const HierarchicalId& id) const
{
    if (!m_gate.isOnGuiThread()) { return std::nullopt; }
    return m_manager.group(id);
}

NotificationId PluginNotifications::post(Notification notification)
{
    if (!m_gate.canContribute() || !isOwnGroup(notification.groupId)) {
        return {};
    }
    return m_manager.post(std::move(notification));
}

void PluginNotifications::remove(NotificationId id)
{
    if (!m_gate.canRemove()) { return; }
    const auto notification = m_manager.notification(id);
    if (!notification.has_value()) { return; }
    if (isOwnGroup(notification->groupId)) { m_manager.remove(id); }
}

bool PluginNotifications::isOwnGroup(const HierarchicalId& id) const
{
    if (std::ranges::find(m_groups, id) != m_groups.end()) { return true; }
    m_gate.refuse(std::format(
        R"(it didn't register the Notification Group "{}")", id.name()));
    return false;
}
