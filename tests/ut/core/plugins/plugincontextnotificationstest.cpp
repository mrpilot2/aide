#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <aide/hierarchicalid.hpp>
#include <aide/notification.hpp>
#include <aide/notificationgroup.hpp>
#include <aide/notificationid.hpp>
#include <aide/plugincontext.hpp>

#include "inmemorypluginloader.hpp"
#include "plugincontextfixture.hpp"

using aide::HierarchicalId;
using aide::Notification;
using aide::NotificationGroup;
using aide::NotificationId;
using aide::PluginContext;
using aide::test::InMemoryPlugin;
using aide::test::PluginContextFixture;

namespace
{
    struct NotificationsFixture : PluginContextFixture
    {
        [[nodiscard]] static NotificationGroup group(const HierarchicalId& id)
        {
            NotificationGroup result;
            result.id          = id;
            result.displayName = "Imports";
            return result;
        }

        [[nodiscard]] static Notification withButton(const HierarchicalId& id)
        {
            Notification result;
            result.groupId = id;
            result.title   = "Imported";
            result.actions.push_back({.title = "Show", .handler = [] {
                                      }});
            return result;
        }

        const HierarchicalId IMPORTS{HierarchicalId("com.acme.a")("imports")};
        const HierarchicalId BUILD{HierarchicalId("build")};
    };
} // namespace

TEST_CASE_METHOD(NotificationsFixture,
                 "A plugin's Notification Group is removed after stop(), and "
                 "its notifications lose their buttons",
                 "[Plugins][PluginContext]")
{
    NotificationId posted;
    bool removedWhenDestroyed{false};
    InMemoryPlugin plugin;
    plugin.onDestroy = [&] {
        const auto notification = notifications.notification(posted);
        removedWhenDestroyed    = !notifications.group(IMPORTS).has_value() &&
                               notification.has_value() &&
                               notification->actions.empty(); // NOLINT
    };
    run(
        [&](PluginContext& given) {
            given.notifications().registerGroup(group(IMPORTS));
            posted = given.notifications().post(withButton(IMPORTS));
        },
        plugin);
    REQUIRE(notifications.group(IMPORTS).has_value());
    const auto shown = notifications.notification(posted);
    REQUIRE(shown.has_value());
    REQUIRE(shown->actions.size() == 1); // NOLINT

    manager->stopPlugins();

    REQUIRE(removedWhenDestroyed);
    const auto kept = notifications.notification(posted);
    REQUIRE(kept.has_value());
    REQUIRE(kept->title == "Imported"); // NOLINT
}

TEST_CASE_METHOD(NotificationsFixture,
                 "Notification Groups with an ID that isn't the plugin's are "
                 "refused",
                 "[Plugins][PluginContext]")
{
    const auto foreign = GENERATE(HierarchicalId("build"),
                                  HierarchicalId("com.acme.ab")("imports"));
    run();

    context->notifications().registerGroup(group(foreign));

    REQUIRE_FALSE(notifications.group(foreign).has_value());
    REQUIRE(logger->hasErrorMentioning("com.acme.a: "));
    REQUIRE(logger->hasErrorMentioning(foreign.name()));
}

TEST_CASE_METHOD(NotificationsFixture,
                 "A plugin posts only to the Notification Groups it registered",
                 "[Plugins][PluginContext]")
{
    notifications.registerGroup(group(BUILD));
    run();
    const HierarchicalId unregistered{
        HierarchicalId("com.acme.a")("unregistered")};

    const auto toClient = context->notifications().post(withButton(BUILD));
    const auto toUnregistered =
        context->notifications().post(withButton(unregistered));

    REQUIRE(toClient == NotificationId{});
    REQUIRE(toUnregistered == NotificationId{});
    REQUIRE(notifications.notifications().empty());
    REQUIRE(logger->hasErrorMentioning(unregistered.name()));
}

TEST_CASE_METHOD(NotificationsFixture,
                 "A plugin removes only its own notifications and groups",
                 "[Plugins][PluginContext]")
{
    notifications.registerGroup(group(BUILD));
    const auto clientNotification = notifications.post(withButton(BUILD));
    run();
    context->notifications().registerGroup(group(IMPORTS));
    const auto own = context->notifications().post(withButton(IMPORTS));

    context->notifications().remove(clientNotification);
    REQUIRE_FALSE(context->notifications().removeGroup(BUILD));
    context->notifications().remove(own);
    REQUIRE(context->notifications().removeGroup(IMPORTS));

    REQUIRE(notifications.notification(clientNotification).has_value());
    REQUIRE(notifications.group(BUILD).has_value());
    REQUIRE_FALSE(notifications.notification(own).has_value());
    REQUIRE_FALSE(notifications.group(IMPORTS).has_value());
}
