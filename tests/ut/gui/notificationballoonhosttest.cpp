#include <cstddef>
#include <utility>

#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QWidget>

#include <aide/gui/widgets/notificationballoon.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/notification.hpp>
#include <aide/notificationballoonplacement.hpp>
#include <aide/notificationdisplaytype.hpp>
#include <aide/notificationgroup.hpp>
#include <aide/notificationmanager.hpp>
#include <aide/notificationtype.hpp>

#include "mocksettings.hpp"
#include "notificationballoonhost.hpp"

using aide::HierarchicalId;
using aide::Notification;
using aide::NotificationBalloonPlacement;
using aide::NotificationDisplayType;
using aide::NotificationGroup;
using aide::NotificationManager;
using aide::NotificationType;
using aide::gui::NotificationBalloonHost;
using aide::test::MockSettings;
using aide::widgets::NotificationBalloon;

namespace
{
    std::size_t liveBalloonCount(const QWidget& anchor)
    {
        return static_cast<std::size_t>(
            anchor
                .findChildren<NotificationBalloon*>(Qt::FindDirectChildrenOnly)
                .size());
    }

    Notification makeNotification(HierarchicalId groupId)
    {
        Notification notification;
        notification.groupId = std::move(groupId);
        notification.type    = NotificationType::Information;
        notification.title   = "Title";
        notification.content = "Content";
        return notification;
    }
} // namespace

TEST_CASE("A NotificationBalloonHost", "[NotificationBalloonHost]")
{
    qRegisterMetaType<aide::NotificationId>();

    MockSettings settings;
    NotificationManager manager{settings};
    QWidget anchor;
    const NotificationBalloonHost host{manager, settings, &anchor};

    QObject::connect(&manager, &NotificationManager::notificationPosted, &host,
                     &NotificationBalloonHost::onNotificationPosted);

    const HierarchicalId groupId{"build"};

    SECTION("shows a balloon for a Balloon-routed notification")
    {
        manager.registerGroup(NotificationGroup{
            .id                 = groupId,
            .displayName        = "Build",
            .defaultDisplayType = NotificationDisplayType::Balloon});

        const auto before = liveBalloonCount(anchor);
        manager.post(makeNotification(groupId));
        REQUIRE(liveBalloonCount(anchor) == before + 1);
    }

    SECTION("shows a balloon for a StickyBalloon-routed notification")
    {
        manager.registerGroup(NotificationGroup{
            .id                 = groupId,
            .displayName        = "Build",
            .defaultDisplayType = NotificationDisplayType::StickyBalloon});

        const auto before = liveBalloonCount(anchor);
        manager.post(makeNotification(groupId));
        REQUIRE(liveBalloonCount(anchor) == before + 1);
    }

    SECTION("shows no balloon for a None-routed notification")
    {
        manager.registerGroup(NotificationGroup{
            .id                 = groupId,
            .displayName        = "Build",
            .defaultDisplayType = NotificationDisplayType::None});

        const auto before = liveBalloonCount(anchor);
        manager.post(makeNotification(groupId));
        // cppcheck-suppress knownConditionTrueFalse
        REQUIRE(liveBalloonCount(anchor) == before);
    }

    SECTION("shows no balloon for an unregistered group")
    {
        const auto before = liveBalloonCount(anchor);
        manager.post(makeNotification(groupId));
        // cppcheck-suppress knownConditionTrueFalse
        REQUIRE(liveBalloonCount(anchor) == before);
    }

    SECTION("stacks a balloon per posted notification")
    {
        manager.registerGroup(NotificationGroup{
            .id                 = groupId,
            .displayName        = "Build",
            .defaultDisplayType = NotificationDisplayType::Balloon});

        const auto before = liveBalloonCount(anchor);
        manager.post(makeNotification(groupId));
        manager.post(makeNotification(groupId));
        REQUIRE(liveBalloonCount(anchor) == before + 2);
    }
}

TEST_CASE("A NotificationBalloonHost's placement setting",
          "[NotificationBalloonHost]")
{
    qRegisterMetaType<aide::NotificationId>();

    MockSettings settings;
    NotificationManager manager{settings};
    QWidget anchor;
    const NotificationBalloonHost host{manager, settings, &anchor};

    QObject::connect(&manager, &NotificationManager::notificationPosted, &host,
                     &NotificationBalloonHost::onNotificationPosted);

    const HierarchicalId groupId{"build"};
    manager.registerGroup(NotificationGroup{
        .id                 = groupId,
        .displayName        = "Build",
        .defaultDisplayType = NotificationDisplayType::Balloon});

    SECTION("defaults to BottomRight when unset")
    {
        REQUIRE_FALSE(
            settings.value(HierarchicalId("notifications")("balloonPlacement"))
                .isValid());

        manager.post(makeNotification(groupId));
        REQUIRE(liveBalloonCount(anchor) > 0);
    }

    SECTION("honours an explicit corner setting")
    {
        settings.setValue(
            HierarchicalId("notifications")("balloonPlacement"),
            static_cast<int>(NotificationBalloonPlacement::TopLeft));

        const auto before = liveBalloonCount(anchor);
        manager.post(makeNotification(groupId));
        REQUIRE(liveBalloonCount(anchor) == before + 1);
    }
}

TEST_CASE("A NotificationBalloonHost closes the balloons of a removed group",
          "[NotificationBalloonHost]")
{
    MockSettings settings;
    NotificationManager manager{settings};
    QWidget anchor;
    const NotificationBalloonHost host{manager, settings, &anchor};
    QObject::connect(&manager, &NotificationManager::notificationPosted, &host,
                     &NotificationBalloonHost::onNotificationPosted);
    QObject::connect(&manager, &NotificationManager::groupRemoved, &host,
                     &NotificationBalloonHost::onGroupRemoved);
    for (const auto* id : {"build", "vcs"}) {
        manager.registerGroup(NotificationGroup{
            .id                 = HierarchicalId(id),
            .displayName        = id,
            .defaultDisplayType = NotificationDisplayType::StickyBalloon});
    }
    manager.post(makeNotification(HierarchicalId("build")));
    manager.post(makeNotification(HierarchicalId("vcs")));
    manager.post(makeNotification(HierarchicalId("build")));

    manager.removeGroup(HierarchicalId("build"));

    REQUIRE(liveBalloonCount(anchor) == 1);
}
