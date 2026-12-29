#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <aide/notificationmanager.hpp>
#include <aide/pluginrecord.hpp>

#include "mocksettings.hpp"
#include "plugins/pluginproblemsnotifier.hpp"

using aide::NotificationManager;
using aide::NotificationType;
using aide::PluginId;
using aide::PluginRecord;
using aide::PluginState;
using aide::core::PluginProblemsNotifier;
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
            const std::vector<PluginRecord>& plugins,
            const std::vector<PluginRecord>& notRunning = {})
        {
            NotificationManager notifications{settings};
            PluginProblemsNotifier{notifications, settings}.notify(plugins,
                                                                   notRunning);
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
    REQUIRE(start({makeRecord("com.acme.b", PluginState::Running)}).empty());
}

TEST_CASE_METHOD(NotifierFixture,
                 "One notification covers all plugins that failed to start",
                 "[Plugins]")
{
    const std::vector plugins{makeRecord("com.acme.a", PluginState::Failed),
                              makeRecord("com.acme.b", PluginState::Running),
                              makeRecord("com.acme.c", PluginState::Failed)};

    const auto posted = start(plugins);

    REQUIRE(posted.size() == 1);
    REQUIRE(posted.front().type == NotificationType::Error);
    REQUIRE(posted.front().content ==
            "Name of com.acme.a: Reason of com.acme.a\n"
            "Name of com.acme.c: Reason of com.acme.c");
    // They are tried again at each start, so the user is told each time.
    REQUIRE(start(plugins).size() == 1);
}

TEST_CASE_METHOD(NotifierFixture,
                 "Failed and incompatible plugins are reported separately",
                 "[Plugins]")
{
    REQUIRE(start({incompatible("com.acme.a"),
                   makeRecord("com.acme.b", PluginState::Failed)})
                .size() == 2);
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
    const PluginProblemsNotifier notifier{notifications, settings};

    REQUIRE(notifications.groups().size() == 1);
    REQUIRE(notifications.groups().front().displayName == "Plugins");
}

TEST_CASE_METHOD(NotifierFixture,
                 "The plugins whose dependencies can't run are in the "
                 "notification of those that failed",
                 "[Plugins][Dependencies]")
{
    const std::vector notRunning{
        makeRecord("com.acme.b", PluginState::NotRunning),
        makeRecord("com.acme.c", PluginState::NotRunning)};

    const auto posted =
        start({makeRecord("com.acme.a", PluginState::Failed)}, notRunning);

    REQUIRE(posted.size() == 1);
    REQUIRE(posted.front().type == NotificationType::Error);
    REQUIRE(posted.front().title == "Plugins that can't run");
    REQUIRE(posted.front().content ==
            "Name of com.acme.a: Reason of com.acme.a\n"
            "Name of com.acme.b: Reason of com.acme.b\n"
            "Name of com.acme.c: Reason of com.acme.c");
    REQUIRE(start({}, notRunning).size() == 1);
}

TEST_CASE_METHOD(NotifierFixture,
                 "The notifications say which plugins are required",
                 "[Plugins][Dependencies]")
{
    auto failed      = makeRecord("com.acme.a", PluginState::Failed);
    failed.required  = true;
    auto blocked     = makeRecord("com.acme.b", PluginState::NotRunning);
    blocked.required = true;

    const auto posted = start({failed}, {blocked});

    REQUIRE(posted.size() == 1);
    REQUIRE(posted.front().content ==
            "Name of com.acme.a (required): Reason of com.acme.a\n"
            "Name of com.acme.b (required): Reason of com.acme.b");
}
