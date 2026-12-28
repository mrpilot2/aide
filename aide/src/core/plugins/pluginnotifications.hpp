#ifndef AIDE_PLUGIN_NOTIFICATIONS_HPP
#define AIDE_PLUGIN_NOTIFICATIONS_HPP

#include <vector>

#include <aide/hierarchicalid.hpp>
#include <aide/notificationcontributionsinterface.hpp>

namespace aide
{
    class NotificationManagerInterface;
} // namespace aide

namespace aide::core
{
    class ContributionGate;

    /**
     * @brief Passes a Plugin's Notification Groups and notifications on to
     * the Notification Manager, and remembers the groups to remove them
     * again.
     *
     * Group IDs must start with the Plugin ID. The Plugin posts to and removes
     * notifications of the groups it registered only.
     */
    class PluginNotifications : public NotificationContributionsInterface
    {
    public:
        /// @param gate and @p manager must outlive this object.
        PluginNotifications(const ContributionGate& gate,
                            NotificationManagerInterface& manager);

        /// Removes the Plugin's groups, which takes the buttons from their
        /// notifications and closes their balloons. Close the gate before.
        void removeAll();

        void registerGroup(NotificationGroup group) override;

        bool removeGroup(const HierarchicalId& id) override;

        [[nodiscard]] std::optional<NotificationGroup> group(
            const HierarchicalId& id) const override;

        NotificationId post(Notification notification) override;

        void remove(NotificationId id) override;

    private:
        /// Whether the plugin registered the group; logs an error if not.
        [[nodiscard]] bool isOwnGroup(const HierarchicalId& id) const;

        const ContributionGate& m_gate;
        NotificationManagerInterface& m_manager;
        std::vector<HierarchicalId> m_groups;
    };
} // namespace aide::core

#endif // AIDE_PLUGIN_NOTIFICATIONS_HPP
