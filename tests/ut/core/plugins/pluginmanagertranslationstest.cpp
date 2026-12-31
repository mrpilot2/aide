#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <aide/plugincontext.hpp>
#include <aide/pluginid.hpp>
#include <aide/pluginrecord.hpp>

#include "inmemorypluginloader.hpp"
#include "pluginmanagerfixture.hpp"

using aide::PluginContext;
using aide::PluginId;
using aide::PluginStartResult;
using aide::PluginState;
using aide::test::InMemoryPlugin;
using aide::test::PluginManagerFixture;

using Events = std::vector<std::string>;

namespace
{
    // Records the plugin's calls next to the fixture's translation events.
    InMemoryPlugin recordingPlugin(Events& events, bool succeeds = true)
    {
        InMemoryPlugin plugin;
        plugin.onStart = [&events, succeeds](PluginContext&) {
            events.emplace_back("start");
            if (succeeds) { return PluginStartResult::success(); }
            return PluginStartResult::failure("No license");
        };
        plugin.onStop = [&events] {
            events.emplace_back("stop");
        };
        plugin.onDestroy = [&events] {
            events.emplace_back("destroy");
        };
        return plugin;
    }
} // namespace

TEST_CASE_METHOD(PluginManagerFixture,
                 "A plugin's translations are there from before start() until "
                 "it is destroyed",
                 "[Plugins]")
{
    loader.addPlugin("/plugins", "com.acme.a",
                     recordingPlugin(translationEvents));
    auto manager = createManager();

    REQUIRE(manager->startPlugins().empty());
    manager->stopPlugins();

    REQUIRE(translationEvents == Events{"install com.acme.a", "start", "stop",
                                        "destroy", "remove com.acme.a"});
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "A plugin's translations are removed after a failed start",
                 "[Plugins]")
{
    loader.addPlugin("/plugins", "com.acme.a",
                     recordingPlugin(translationEvents, false));
    auto manager = createManager();

    static_cast<void>(manager->startPlugins());

    REQUIRE(record(*manager, "com.acme.a").state == PluginState::Failed);
    REQUIRE(translationEvents == Events{"install com.acme.a", "start",
                                        "destroy", "remove com.acme.a"});
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "A plugin that can't be loaded gets no translations",
                 "[Plugins]")
{
    InMemoryPlugin unloadable;
    unloadable.loadError = "No such symbol";
    loader.addPlugin("/plugins", "com.acme.a", unloadable);
    auto manager = createManager();

    static_cast<void>(manager->startPlugins());

    REQUIRE(record(*manager, "com.acme.a").state == PluginState::Failed);
    REQUIRE(translationEvents.empty());
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "A restarted plugin gets its translations again", "[Plugins]")
{
    loader.addPlugin("/plugins", "com.acme.a",
                     recordingPlugin(translationEvents));
    auto manager = createManager();
    REQUIRE(manager->startPlugins().empty());

    static_cast<void>(manager->applyChoices({{PluginId{"com.acme.a"}, false}}));
    static_cast<void>(manager->applyChoices({{PluginId{"com.acme.a"}, true}}));

    REQUIRE(translationEvents == Events{"install com.acme.a", "start", "stop",
                                        "destroy", "remove com.acme.a",
                                        "install com.acme.a", "start"});
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "Destroying the manager logs translations it can't remove",
                 "[Plugins]")
{
    loader.addPlugin("/plugins", "com.acme.a");
    auto manager = createManager();
    REQUIRE(manager->startPlugins().empty());
    failRemovingTranslations = true;

    manager.reset();

    REQUIRE(logger->hasErrorMentioning("no translator"));
}
