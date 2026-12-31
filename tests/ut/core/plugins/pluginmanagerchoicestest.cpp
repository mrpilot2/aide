#include <algorithm>
#include <optional>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <QJsonArray>
#include <QJsonObject>
#include <QSignalSpy>
#include <QString>

#include <aide/pluginid.hpp>
#include <aide/pluginrecord.hpp>

#include "inmemorypluginloader.hpp"
#include "pluginmanagerfixture.hpp"
#include "plugins/enabledchoices.hpp"
#include "plugins/pluginmanager.hpp"

using aide::PluginId;
using aide::PluginListInterface;
using aide::PluginStartResult;
using aide::PluginState;
using aide::core::EnabledChoices;
using aide::test::InMemoryPlugin;
using aide::test::PluginManagerFixture;

using Events = std::vector<std::string>;

namespace
{
    constexpr auto location{"/plugins"};

    QJsonObject needing(const QString& id, bool optional = false)
    {
        QJsonObject entry{{"id", id}};
        if (optional) { entry["optional"] = true; }
        return {{"dependencies", QJsonArray{entry}}};
    }

    QJsonObject restartRequiring()
    {
        return {{"requiresRestart", true}};
    }

    // The starts and stops among the events, without loads, questions and
    // destructions.
    Events startsAndStops(const Events& events)
    {
        Events result;
        std::ranges::copy_if(events, std::back_inserter(result),
                             [](const std::string& event) {
                                 return event.starts_with("start ") ||
                                        event.starts_with("stop ");
                             });
        return result;
    }

    // The events since the first @p count.
    Events since(const Events& events, std::size_t count)
    {
        return {events.begin() + static_cast<std::ptrdiff_t>(count),
                events.end()};
    }

    struct ChoicesFixture : PluginManagerFixture
    {
        // Creates the manager and starts the plugins.
        aide::core::PluginManager& started()
        {
            manager = createManager();
            static_cast<void>(manager->startPlugins());
            startEvents = loader.events().size();
            return *manager;
        }

        // A disabled plugin com.acme.a whose start() fails, and started().
        aide::core::PluginManager& startedWithFailingPlugin()
        {
            rules.disabledByDefault.insert(PluginId{"com.acme.a"});
            InMemoryPlugin failing;
            failing.onStart = [](aide::PluginContext& /*context*/) {
                return PluginStartResult::failure("No license");
            };
            loader.addPlugin(location, "com.acme.a", failing);
            return started();
        }

        [[nodiscard]] Events eventsSinceStart() const
        {
            return startsAndStops(since(loader.events(), startEvents));
        }

        [[nodiscard]] std::optional<bool> savedChoice(const char* id)
        {
            return EnabledChoices{settings}.choice(PluginId{id});
        }

        std::unique_ptr<aide::core::PluginManager> manager;
        std::size_t startEvents{0};
    };
} // namespace

TEST_CASE("Disabling a running plugin stops and destroys it", "[PluginChoices]")
{
    ChoicesFixture fixture;
    fixture.loader.addPlugin(location, "com.acme.a");
    auto& manager = fixture.started();

    const auto result = manager.applyChoices({{PluginId{"com.acme.a"}, false}});

    REQUIRE(result.restartReasons.isEmpty());
    REQUIRE(result.startFailures.empty());
    REQUIRE(fixture.eventsSinceStart() == Events{"stop com.acme.a"});
    REQUIRE(fixture.loader.events().back() == "destroy com.acme.a");
    const auto record = PluginManagerFixture::record(manager, "com.acme.a");
    REQUIRE(record.state == PluginState::NotRunning);
    REQUIRE_FALSE(record.enabled);
    REQUIRE_FALSE(record.restartRequired);
    REQUIRE(fixture.savedChoice("com.acme.a") == false);
}

TEST_CASE("Enabling a plugin again starts a new plugin object",
          "[PluginChoices]")
{
    ChoicesFixture fixture;
    fixture.loader.addPlugin(location, "com.acme.a");
    auto& manager = fixture.started();
    static_cast<void>(manager.applyChoices({{PluginId{"com.acme.a"}, false}}));

    const auto result = manager.applyChoices({{PluginId{"com.acme.a"}, true}});

    REQUIRE(result.restartReasons.isEmpty());
    REQUIRE(
        since(fixture.loader.events(), fixture.loader.events().size() - 2) ==
        Events{"load com.acme.a", "start com.acme.a"});
    REQUIRE(PluginManagerFixture::record(manager, "com.acme.a").state ==
            PluginState::Running);
    REQUIRE(fixture.savedChoice("com.acme.a") == true);
}

TEST_CASE(
    "Disabling a plugin stops its dependents first, which keep their "
    "choice",
    "[PluginChoices]")
{
    ChoicesFixture fixture;
    fixture.loader.addPlugin(location, "com.acme.a");
    fixture.loader.addPluginWithFields(location, "com.acme.b",
                                       needing("com.acme.a"));
    auto& manager = fixture.started();

    static_cast<void>(manager.applyChoices({{PluginId{"com.acme.a"}, false}}));

    REQUIRE(fixture.eventsSinceStart() ==
            Events{"stop com.acme.b", "stop com.acme.a"});
    const auto dependent = PluginManagerFixture::record(manager, "com.acme.b");
    REQUIRE(dependent.state == PluginState::NotRunning);
    REQUIRE(dependent.enabled);
    REQUIRE(dependent.reason == "Needs Name of com.acme.a, which is disabled");
    REQUIRE_FALSE(fixture.savedChoice("com.acme.b"));
    REQUIRE(manager.unexpectedlyNotRunning().empty());

    SECTION("and enabling it starts them again")
    {
        static_cast<void>(
            manager.applyChoices({{PluginId{"com.acme.a"}, true}}));

        REQUIRE(PluginManagerFixture::record(manager, "com.acme.b").state ==
                PluginState::Running);
        REQUIRE(PluginManagerFixture::record(manager, "com.acme.b")
                    .reason.isEmpty());
    }
}

TEST_CASE("A plugin that requires a restart changes nothing before it",
          "[PluginChoices]")
{
    ChoicesFixture fixture;
    fixture.loader.addPluginWithFields(location, "com.acme.a",
                                       restartRequiring());
    auto& manager = fixture.started();

    const auto result = manager.applyChoices({{PluginId{"com.acme.a"}, false}});

    REQUIRE(
        result.restartReasons ==
        QStringList{
            "Name of com.acme.a starts and stops only with the application"});
    REQUIRE(fixture.eventsSinceStart().empty());
    auto record = PluginManagerFixture::record(manager, "com.acme.a");
    REQUIRE(record.state == PluginState::Running);
    REQUIRE(record.restartRequired);
    REQUIRE_FALSE(record.enabled);
    REQUIRE(fixture.savedChoice("com.acme.a") == false);

    SECTION("switching the choice back removes the marker")
    {
        static_cast<void>(
            manager.applyChoices({{PluginId{"com.acme.a"}, true}}));

        record = PluginManagerFixture::record(manager, "com.acme.a");
        REQUIRE_FALSE(record.restartRequired);
        REQUIRE(record.state == PluginState::Running);
    }
}

TEST_CASE("A plugin waiting for a restart doesn't hold up unrelated choices",
          "[PluginChoices]")
{
    ChoicesFixture fixture;
    fixture.loader.addPluginWithFields(location, "com.acme.a",
                                       restartRequiring());
    fixture.loader.addPlugin(location, "com.acme.c");
    auto& manager = fixture.started();
    static_cast<void>(manager.applyChoices({{PluginId{"com.acme.a"}, false}}));

    const auto result = manager.applyChoices({{PluginId{"com.acme.c"}, false}});

    REQUIRE(result.restartReasons.isEmpty());
    REQUIRE(fixture.eventsSinceStart() == Events{"stop com.acme.c"});
    REQUIRE_FALSE(
        PluginManagerFixture::record(manager, "com.acme.c").restartRequired);
    const auto waiting = PluginManagerFixture::record(manager, "com.acme.a");
    REQUIRE(waiting.state == PluginState::Running);
    REQUIRE(waiting.restartRequired);
}

TEST_CASE("A dependent that can't stop now keeps the whole set running",
          "[PluginChoices]")
{
    ChoicesFixture fixture;
    fixture.loader.addPlugin(location, "com.acme.a");
    InMemoryPlugin busy;
    busy.onCannotStop = [] {
        return QString{"Saving a file"};
    };
    fixture.loader.addPluginWithFields(location, "com.acme.b",
                                       needing("com.acme.a"), busy);
    auto& manager = fixture.started();

    const auto result = manager.applyChoices({{PluginId{"com.acme.a"}, false}});

    REQUIRE(result.restartReasons ==
            QStringList{"Name of com.acme.b can't stop now: Saving a file"});
    REQUIRE(fixture.eventsSinceStart().empty());
    for (const auto* id : {"com.acme.a", "com.acme.b"}) {
        const auto record = PluginManagerFixture::record(manager, id);
        REQUIRE(record.state == PluginState::Running);
        REQUIRE(record.restartRequired);
    }
    REQUIRE(fixture.savedChoice("com.acme.a") == false);
}

TEST_CASE("Enabling a plugin that fails to start returns its error",
          "[PluginChoices]")
{
    ChoicesFixture fixture;
    auto& manager = fixture.startedWithFailingPlugin();

    const auto result = manager.applyChoices({{PluginId{"com.acme.a"}, true}});

    REQUIRE(result.startFailures.size() == 1);
    REQUIRE(result.startFailures.front().reason == "No license");
    REQUIRE(PluginManagerFixture::record(manager, "com.acme.a").state ==
            PluginState::Failed);
}

TEST_CASE("Switching a failed plugin off and on again tries it again",
          "[PluginChoices]")
{
    ChoicesFixture fixture;
    auto& manager = fixture.startedWithFailingPlugin();
    static_cast<void>(manager.applyChoices({{PluginId{"com.acme.a"}, true}}));

    static_cast<void>(manager.applyChoices({{PluginId{"com.acme.a"}, false}}));
    REQUIRE(PluginManagerFixture::record(manager, "com.acme.a").state ==
            PluginState::NotRunning);
    const auto again = manager.applyChoices({{PluginId{"com.acme.a"}, true}});

    REQUIRE(again.startFailures.size() == 1);
    REQUIRE(std::ranges::count(fixture.loader.events(), "start com.acme.a") ==
            2);
}

TEST_CASE("Switching an Optional Dependency restarts its running dependents",
          "[PluginChoices]")
{
    ChoicesFixture fixture;
    fixture.loader.addPlugin(location, "com.acme.a");
    fixture.loader.addPluginWithFields(location, "com.acme.b",
                                       needing("com.acme.a", true));
    auto& manager = fixture.started();

    static_cast<void>(manager.applyChoices({{PluginId{"com.acme.a"}, false}}));

    REQUIRE(fixture.eventsSinceStart() ==
            Events{"stop com.acme.b", "stop com.acme.a", "start com.acme.b"});
    REQUIRE(PluginManagerFixture::record(manager, "com.acme.b").state ==
            PluginState::Running);

    SECTION("and back on")
    {
        static_cast<void>(
            manager.applyChoices({{PluginId{"com.acme.a"}, true}}));

        REQUIRE(
            // cppcheck-suppress knownConditionTrueFalse
            since(fixture.eventsSinceStart(), 3) ==
            Events{"stop com.acme.b", "start com.acme.a", "start com.acme.b"});
    }
}

TEST_CASE(
    "A dependent that can't restart for an Optional Dependency is "
    "marked restart required",
    "[PluginChoices]")
{
    ChoicesFixture fixture;
    fixture.loader.addPlugin(location, "com.acme.a");
    auto fields               = needing("com.acme.a", true);
    fields["requiresRestart"] = true;
    fixture.loader.addPluginWithFields(location, "com.acme.b", fields);
    auto& manager = fixture.started();

    const auto result = manager.applyChoices({{PluginId{"com.acme.a"}, false}});

    REQUIRE(result.restartReasons.size() == 1);
    REQUIRE(fixture.eventsSinceStart().empty());
    REQUIRE(
        PluginManagerFixture::record(manager, "com.acme.a").restartRequired);
    REQUIRE(
        PluginManagerFixture::record(manager, "com.acme.b").restartRequired);
}

TEST_CASE("Choices made before the plugins start are only saved",
          "[PluginChoices]")
{
    ChoicesFixture fixture;
    fixture.loader.addPlugin(location, "com.acme.a");
    const auto manager = fixture.createManager();

    const auto result =
        manager->applyChoices({{PluginId{"com.acme.a"}, false}});

    REQUIRE(result.restartReasons.isEmpty());
    REQUIRE(fixture.loader.events().empty());
    REQUIRE(fixture.savedChoice("com.acme.a") == false);
    static_cast<void>(manager->startPlugins());
    REQUIRE(fixture.loader.events().empty());
}

TEST_CASE("The choice of a Required Plugin can't be changed", "[PluginChoices]")
{
    ChoicesFixture fixture;
    fixture.rules.required.insert(PluginId{"com.acme.a"});
    fixture.loader.addPlugin(location, "com.acme.a");
    auto& manager = fixture.started();

    static_cast<void>(manager.applyChoices({{PluginId{"com.acme.a"}, false}}));

    REQUIRE(fixture.eventsSinceStart().empty());
    REQUIRE_FALSE(fixture.savedChoice("com.acme.a"));
    REQUIRE(PluginManagerFixture::record(manager, "com.acme.a").enabled);
}

TEST_CASE("Applied choices signal the plugins that changed", "[PluginChoices]")
{
    ChoicesFixture fixture;
    fixture.loader.addPlugin(location, "com.acme.a");
    fixture.loader.addPlugin(location, "com.acme.other");
    auto& manager = fixture.started();
    const QSignalSpy spy{&manager, &PluginListInterface::pluginStateChanged};

    static_cast<void>(manager.applyChoices({{PluginId{"com.acme.a"}, false}}));

    REQUIRE_FALSE(spy.isEmpty());
    for (const auto& arguments : spy) {
        REQUIRE(arguments.at(0).value<PluginId>() == PluginId{"com.acme.a"});
    }
}
