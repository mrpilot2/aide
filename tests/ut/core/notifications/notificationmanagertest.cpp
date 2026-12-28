#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <QSignalSpy>

#include <aide/hierarchicalid.hpp>
#include <aide/notificationmanager.hpp>

#include "mocksettings.hpp"

using aide::HierarchicalId;
using aide::Notification;
using aide::NotificationDisplayType;
using aide::NotificationGroup;
using aide::NotificationManager;
using aide::NotificationType;
using aide::test::MockSettings;

namespace
{
    constexpr quint64 NON_EXISTENT_NOTIFICATION_ID = 999;

    Notification makeNotification(HierarchicalId groupId)
    {
        Notification notification;
        notification.groupId = std::move(groupId);
        notification.type    = NotificationType::Information;
        notification.title   = "Title";
        notification.content = "Content";
        return notification;
    }

    NotificationGroup makeGroup(const char* id)
    {
        return {.id                 = HierarchicalId(id),
                .displayName        = id,
                .defaultDisplayType = NotificationDisplayType::Balloon};
    }
} // namespace

TEST_CASE("A new notification manager", "[NotificationManager]")
{
    MockSettings settings;
    const NotificationManager manager{settings};

    SECTION("has no notifications")
    {
        REQUIRE(manager.notifications().empty());
    }

    SECTION("has no unread notifications")
    {
        REQUIRE_FALSE(manager.hasUnread());
    }

    SECTION("is not in Do Not Disturb mode")
    {
        REQUIRE_FALSE(manager.doNotDisturb());
    }

    SECTION("has no group registered")
    {
        REQUIRE_FALSE(manager.group(HierarchicalId("build")).has_value());
    }
}

TEST_CASE("Removing a notification group removes only that group",
          "[NotificationManager]")
{
    MockSettings settings;
    NotificationManager manager{settings};
    manager.registerGroup(makeGroup("build"));
    manager.registerGroup(makeGroup("deploy"));

    REQUIRE(manager.removeGroup(HierarchicalId("build")));

    REQUIRE_FALSE(manager.group(HierarchicalId("build")).has_value());
    REQUIRE(manager.groups().size() == 1);
    REQUIRE(manager.groups().front().displayName == "deploy");
}

TEST_CASE("Removing a notification group announces it", "[NotificationManager]")
{
    MockSettings settings;
    NotificationManager manager{settings};
    manager.registerGroup(makeGroup("build"));
    std::vector<std::string> removed;
    QObject::connect(
        &manager, &NotificationManager::groupRemoved, &manager,
        [&removed](const HierarchicalId& id) { removed.push_back(id.name()); });

    REQUIRE_FALSE(manager.removeGroup(HierarchicalId("unknown")));
    REQUIRE(removed.empty());

    manager.removeGroup(HierarchicalId("build"));
    REQUIRE(removed == std::vector<std::string>{"build"});
}

TEST_CASE("Removing a notification group keeps its notifications in the log",
          "[NotificationManager]")
{
    MockSettings settings;
    NotificationManager manager{settings};
    manager.registerGroup(makeGroup("build"));
    const auto id = manager.post(makeNotification(HierarchicalId("build")));

    manager.removeGroup(HierarchicalId("build"));

    REQUIRE(manager.notification(id).has_value());
}

TEST_CASE(
    "Removing a notification group removes the buttons of its "
    "notifications",
    "[NotificationManager]")
{
    MockSettings settings;
    NotificationManager manager{settings};
    manager.registerGroup(makeGroup("build"));
    manager.registerGroup(makeGroup("vcs"));
    auto withButton = [](const char* group) {
        auto notification = makeNotification(HierarchicalId(group));
        notification.actions.push_back({.title = "Open", .handler = [] {
                                        }});
        return notification;
    };
    const auto build = manager.post(withButton("build"));
    const auto vcs   = manager.post(withButton("vcs"));
    const QSignalSpy updated{&manager,
                             &NotificationManager::notificationUpdated};

    manager.removeGroup(HierarchicalId("build"));

    // The number of buttons, if the notification is in the log.
    auto buttonsOf = [&manager](aide::NotificationId id) {
        const auto notification = manager.notification(id);
        return notification ? std::optional{notification->actions.size()}
                            : std::nullopt;
    };
    REQUIRE(buttonsOf(build) == 0U);
    REQUIRE(buttonsOf(vcs) == 1U);
    REQUIRE(updated.size() == 1);
    REQUIRE(updated.at(0).at(0).value<aide::NotificationId>() == build);
}

TEST_CASE("A notification group registered again has the user's saved choice",
          "[NotificationManager]")
{
    MockSettings settings;
    NotificationManager manager{settings};
    manager.registerGroup(makeGroup("build"));
    settings.setValue(HierarchicalId("notifications")("build")("displayType"),
                      static_cast<int>(NotificationDisplayType::StickyBalloon));

    manager.removeGroup(HierarchicalId("build"));
    manager.registerGroup(makeGroup("build"));

    const auto id = manager.post(makeNotification(HierarchicalId("build")));
    REQUIRE(manager.resolvedDisplayType(id) ==
            NotificationDisplayType::StickyBalloon);
}

TEST_CASE("Any notification manager", "[NotificationManager]")
{
    qRegisterMetaType<aide::NotificationId>();

    MockSettings settings;
    NotificationManager manager{settings};

    const HierarchicalId groupId{"build"};

    SECTION("can register a group and look it up")
    {
        manager.registerGroup(NotificationGroup{
            .id                 = groupId,
            .displayName        = "Build",
            .defaultDisplayType = NotificationDisplayType::Balloon});

        const auto group = manager.group(groupId);
        REQUIRE(group.has_value());
        REQUIRE(group->displayName == "Build"); // NOLINT
    }

    SECTION("groups lists every registered group")
    {
        manager.registerGroup(NotificationGroup{
            .id                 = groupId,
            .displayName        = "Build",
            .defaultDisplayType = NotificationDisplayType::Balloon});
        manager.registerGroup(NotificationGroup{
            .id                 = HierarchicalId("vcs"),
            .displayName        = "VCS",
            .defaultDisplayType = NotificationDisplayType::None});

        const auto groups = manager.groups();
        REQUIRE(groups.size() == 2);

        const auto hasGroup = [&groups](const QString& displayName) {
            return std::ranges::any_of(
                groups, [&displayName](const NotificationGroup& group) {
                    return group.displayName == displayName;
                });
        };
        REQUIRE(hasGroup("Build"));
        REQUIRE(hasGroup("VCS"));
    }

    SECTION("groups is empty for a manager with no registered groups")
    {
        REQUIRE(manager.groups().empty());
    }

    SECTION("post assigns a monotonic id and a timestamp")
    {
        const auto firstId  = manager.post(makeNotification(groupId));
        const auto secondId = manager.post(makeNotification(groupId));

        REQUIRE(firstId != secondId);

        const auto first = manager.notification(firstId);
        REQUIRE(first.has_value());
        REQUIRE_FALSE(first->timestamp.isNull()); // NOLINT
    }

    SECTION("post appends to the log")
    {
        manager.post(makeNotification(groupId));
        manager.post(makeNotification(groupId));

        REQUIRE(manager.notifications().size() == 2);
    }

    SECTION("post emits notificationPosted")
    {
        const QSignalSpy spy(&manager,
                             &aide::NotificationManager::notificationPosted);

        manager.post(makeNotification(groupId));

        REQUIRE(spy.count() == 1);
    }

    SECTION("post sets hasUnread")
    {
        const QSignalSpy spy(&manager,
                             &aide::NotificationManager::unreadChanged);

        manager.post(makeNotification(groupId));

        REQUIRE(manager.hasUnread());
        REQUIRE(spy.count() == 1);
    }

    SECTION("global markRead clears hasUnread without touching per-id state")
    {
        const auto id = manager.post(makeNotification(groupId));

        manager.markRead();

        REQUIRE_FALSE(manager.hasUnread());
        REQUIRE_FALSE(manager.isRead(id));
    }

    SECTION("per-id markRead marks only that notification as read")
    {
        const auto id = manager.post(makeNotification(groupId));

        const QSignalSpy spy(&manager,
                             &aide::NotificationManager::notificationUpdated);

        manager.markRead(id);

        REQUIRE(manager.isRead(id));
        REQUIRE(spy.count() == 1);
    }

    SECTION("non existing notifications are not read")
    {
        REQUIRE_FALSE(
            manager.isRead(aide::NotificationId{NON_EXISTENT_NOTIFICATION_ID}));
    }

    SECTION("remove deletes the notification and emits notificationRemoved")
    {
        const auto id = manager.post(makeNotification(groupId));

        const QSignalSpy spy(&manager,
                             &aide::NotificationManager::notificationRemoved);

        manager.remove(id);

        REQUIRE_FALSE(manager.notification(id).has_value());
        REQUIRE(spy.count() == 1);
    }

    SECTION("removing a non existing notification does not emit a signal")
    {
        const QSignalSpy spy(&manager,
                             &aide::NotificationManager::notificationRemoved);

        manager.remove(aide::NotificationId{NON_EXISTENT_NOTIFICATION_ID});

        REQUIRE(spy.count() == 0);
    }

    SECTION("clearAll empties the log and emits notificationsCleared")
    {
        manager.post(makeNotification(groupId));
        manager.post(makeNotification(groupId));

        const QSignalSpy spy(&manager,
                             &aide::NotificationManager::notificationsCleared);

        manager.clearAll();

        REQUIRE(manager.notifications().empty());
        REQUIRE(spy.count() == 1);
    }

    SECTION("resolvedDisplayType falls back to the group default")
    {
        manager.registerGroup(NotificationGroup{
            .id                 = groupId,
            .displayName        = "Build",
            .defaultDisplayType = NotificationDisplayType::StickyBalloon});

        const auto id = manager.post(makeNotification(groupId));

        REQUIRE(manager.resolvedDisplayType(id) ==
                NotificationDisplayType::StickyBalloon);
    }

    SECTION("resolvedDisplayType is None for an unregistered group")
    {
        const auto id = manager.post(makeNotification(groupId));

        REQUIRE(manager.resolvedDisplayType(id) ==
                NotificationDisplayType::None);
    }

    SECTION("resolvedDisplayType honours a per-group settings override")
    {
        manager.registerGroup(NotificationGroup{
            .id                 = groupId,
            .displayName        = "Build",
            .defaultDisplayType = NotificationDisplayType::Balloon});

        settings.setValue(
            HierarchicalId("notifications")("build")("displayType"),
            static_cast<int>(NotificationDisplayType::None));

        const auto id = manager.post(makeNotification(groupId));

        REQUIRE(manager.resolvedDisplayType(id) ==
                NotificationDisplayType::None);
    }

    SECTION("resolvedDisplayType is None while Do Not Disturb is active")
    {
        manager.registerGroup(NotificationGroup{
            .id                 = groupId,
            .displayName        = "Build",
            .defaultDisplayType = NotificationDisplayType::Balloon});

        manager.setDoNotDisturb(true);

        const auto id = manager.post(makeNotification(groupId));

        REQUIRE(manager.resolvedDisplayType(id) ==
                NotificationDisplayType::None);
    }

    SECTION("resolvedDisplayType is frozen at post time")
    {
        manager.registerGroup(NotificationGroup{
            .id                 = groupId,
            .displayName        = "Build",
            .defaultDisplayType = NotificationDisplayType::Balloon});

        const auto id = manager.post(makeNotification(groupId));

        manager.setDoNotDisturb(true);

        REQUIRE(manager.resolvedDisplayType(id) ==
                NotificationDisplayType::Balloon);
    }

    SECTION("doNotDisturb can be toggled")
    {
        manager.setDoNotDisturb(true);
        REQUIRE(manager.doNotDisturb());

        manager.setDoNotDisturb(false);
        REQUIRE_FALSE(manager.doNotDisturb());
    }
}
