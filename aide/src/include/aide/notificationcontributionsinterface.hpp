#ifndef AIDE_NOTIFICATION_CONTRIBUTIONS_INTERFACE_HPP
#define AIDE_NOTIFICATION_CONTRIBUTIONS_INTERFACE_HPP

#include <optional>

#include <aide/notification.hpp>
#include <aide/notificationgroup.hpp>
#include <aide/notificationid.hpp>

namespace aide
{
    class HierarchicalId;

    /**
     * @brief Registers Notification Groups and posts notifications: the part
     * of the NotificationManagerInterface that is open to Plugins too.
     */
    class NotificationContributionsInterface
    {
    public:
        virtual ~NotificationContributionsInterface() = default;

        /// Registers @p group, replacing one with the same ID.
        virtual void registerGroup(NotificationGroup group) = 0;

        /**
         * @brief Removes the group from groups() and the settings page.
         *
         * The user's saved choices for the group are kept. Its notifications
         * stay in the log, but lose their buttons; their balloons are
         * closed.
         *
         * @return false if the group is not registered.
         */
        virtual bool removeGroup(const HierarchicalId& id) = 0;

        [[nodiscard]] virtual std::optional<NotificationGroup> group(
            const HierarchicalId& id) const = 0;

        /// Adds @p notification to the log and shows it as its group says.
        virtual NotificationId post(Notification notification) = 0;

        /// Removes the notification from the log.
        virtual void remove(NotificationId id) = 0;
    };
} // namespace aide

#endif // AIDE_NOTIFICATION_CONTRIBUTIONS_INTERFACE_HPP
