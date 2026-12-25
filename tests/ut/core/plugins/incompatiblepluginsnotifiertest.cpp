#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <aide/notificationmanager.hpp>

#include "mocksettings.hpp"
#include "plugins/incompatiblepluginsnotifier.hpp"
#include "plugins/pluginmanager.hpp"

using aide::NotificationManager;
using aide::NotificationType;
using aide::PluginId;
using aide::core::IncompatiblePluginsNotifier;
using aide::core::PluginRecord;
using aide::core::PluginState;
using aide::test::MockSettings;

namespace
{
    PluginRecord makeRecord(const QString& id, PluginState state)
    {
        return {
            .libraryPath = {},
            .descriptor  = {PluginId{id}, "Name of " + id, {1, 2, 3}, "Acme"},
            .state       = state,
            .reason      = "Reason of " + id,
            .details     = {}};
    }

    PluginRecord incompatible(const QString& id)
    {
        return makeRecord(id, PluginState::Incompatible);
    }

    // One start of the application per call of start(), with the settings
    // kept in between.
    struct NotifierFixture
    {
        // The notifications posted at that start.
        std::vector<aide::Notification> start(
            const std::vector<PluginRecord>& plugins)
        {
            NotificationManager notifications{settings};
            IncompatiblePluginsNotifier{notifications, settings}.notify(
                plugins);
            return notifications.notifications();
        }

        MockSettings settings;
    };
} // namespace

TEST_CASE_METHOD(NotifierFixture,
                 "One notification covers all incompatible plugins",
                 "[Plugins]")
{
    const auto posted = start({incompatible("com.acme.a"),
                               makeRecord("com.acme.b", PluginState::Running),
                               incompatible("com.acme.c")});

    REQUIRE(posted.size() == 1);
    REQUIRE(posted.front().type == NotificationType::Warning);
    REQUIRE(posted.front().content.contains("Name of com.acme.a"));
    REQUIRE(posted.front().content.contains("Reason of com.acme.a"));
    REQUIRE(posted.front().content.contains("Name of com.acme.c"));
    REQUIRE_FALSE(posted.front().content.contains("Name of com.acme.b"));
}

TEST_CASE_METHOD(NotifierFixture,
                 "Without incompatible plugins there is no notification",
                 "[Plugins]")
{
    REQUIRE(start({}).empty());
    REQUIRE(start({makeRecord("com.acme.b", PluginState::Failed)}).empty());
}

TEST_CASE_METHOD(NotifierFixture,
                 "The notification repeats only when the incompatible plugins "
                 "change",
                 "[Plugins]")
{
    REQUIRE(start({incompatible("com.acme.a"), incompatible("com.acme.b")})
                .size() == 1);
    REQUIRE(start({incompatible("com.acme.b"), incompatible("com.acme.a")})
                .empty());

    SECTION("one more")
    {
        REQUIRE(start({incompatible("com.acme.a"), incompatible("com.acme.b"),
                       incompatible("com.acme.c")})
                    .size() == 1);
    }
    SECTION("one fewer")
    {
        REQUIRE(start({incompatible("com.acme.a")}).size() == 1);
    }
    SECTION("none for a while")
    {
        REQUIRE(start({}).empty());
        REQUIRE(start({incompatible("com.acme.a"), incompatible("com.acme.b")})
                    .size() == 1);
    }
}

TEST_CASE_METHOD(NotifierFixture,
                 "The notification's group is on the settings page",
                 "[Plugins]")
{
    NotificationManager notifications{settings};
    const IncompatiblePluginsNotifier notifier{notifications, settings};

    REQUIRE(notifications.groups().size() == 1);
    REQUIRE(notifications.groups().front().displayName == "Plugins");
}
