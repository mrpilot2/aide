#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <QJsonObject>
#include <QStringList>

#include <aide/plugincontext.hpp>

#include "inmemorypluginloader.hpp"
#include "plugins/pluginmanager.hpp"
#include "recordinglogger.hpp"

using aide::PluginContext;
using aide::PluginId;
using aide::PluginSdkInfo;
using aide::PluginStartResult;
using aide::core::PluginManager;
using aide::core::PluginState;
using aide::core::RunningApplication;
using aide::test::InMemoryPluginLoader;
using aide::test::RecordingLogger;

using Events = std::vector<std::string>;

namespace
{
    struct PluginManagerFixture
    {
        [[nodiscard]] std::unique_ptr<PluginManager> createManager(
            const QStringList& locations = {"/plugins"},
            const PluginSdkInfo& sdk     = {
                    .applicationId    = "com.example.myapplication",
                    .pluginApiVersion = "4"})
        {
            return std::make_unique<PluginManager>(
                loader, locations,
                RunningApplication{
                    .displayName = "MyApplication",
                    .sdk         = sdk,
                    .buildValues = InMemoryPluginLoader::aideBuildValues()},
                logger);
        }

        // The first plugin with the given ID; fails the test if there is none.
        static aide::core::PluginRecord record(const PluginManager& manager,
                                               const QString& id)
        {
            for (const auto& plugin : manager.plugins()) {
                if (plugin.descriptor.id() == PluginId{id}) { return plugin; }
            }
            FAIL("no plugin " << id.toStdString());
            throw std::logic_error("unreachable");
        }

        InMemoryPluginLoader loader;
        std::shared_ptr<RecordingLogger> logger{
            std::make_shared<RecordingLogger>()};
    };
} // namespace

TEST_CASE_METHOD(PluginManagerFixture,
                 "Finding plugins reads descriptors without loading",
                 "[Plugins]")
{
    loader.addPlugin("/first", "com.acme.one");
    loader.addPlugin("/second", "com.acme.two");
    loader.addPlugin("/elsewhere", "com.acme.three");

    const auto manager = createManager({"/first", "/second"});

    REQUIRE(manager->plugins().size() == 2);
    REQUIRE(record(*manager, "com.acme.one").descriptor.name() ==
            "Name of com.acme.one");
    REQUIRE(record(*manager, "com.acme.two").state == PluginState::NotRunning);
    REQUIRE(loader.events().empty());
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "A library with an unusable descriptor is logged and not run",
                 "[Plugins]")
{
    loader.addLibrary("/plugins", "broken", {{"descriptor", QJsonObject{}}});
    loader.addPlugin("/plugins", "com.acme.good");

    const auto manager = createManager();
    manager->startPlugins();

    REQUIRE(logger->hasErrorMentioning("broken"));
    REQUIRE(manager->plugins().size() == 1);
    REQUIRE(loader.events() ==
            Events{"load com.acme.good", "start com.acme.good"});
}

TEST_CASE_METHOD(
    PluginManagerFixture,
    "A plugin built for something else is Incompatible and not run",
    "[Plugins]")
{
    auto values      = InMemoryPluginLoader::buildValues();
    values["qt"]     = "6.5.0";
    values["spdlog"] = "1.0.0";
    loader.addPlugin("/plugins", "com.acme.a", {}, values);
    loader.addPlugin("/plugins", "com.acme.b");

    const auto manager = createManager();
    manager->startPlugins();
    manager->stopPlugins();

    const auto plugin = record(*manager, "com.acme.a");
    REQUIRE(plugin.state == PluginState::Incompatible);
    REQUIRE(plugin.descriptor.name() == "Name of com.acme.a");
    REQUIRE(plugin.reason ==
            "Built for Qt 6.5.0, this application uses Qt 6.9.2");
    REQUIRE(plugin.details ==
            QStringList{"Built for spdlog 1.0.0, this application uses "
                        "spdlog 1.17.0"});
    REQUIRE(logger->hasErrorMentioning("com.acme.a"));
    REQUIRE(logger->hasErrorMentioning("Qt: expected 6.9.2, found 6.5.0"));
    REQUIRE(logger->hasErrorMentioning("spdlog: expected 1.17.0, found 1.0.0"));
    REQUIRE(loader.events() == Events{"load com.acme.b", "start com.acme.b",
                                      "stop com.acme.b", "destroy com.acme.b"});
}

TEST_CASE_METHOD(
    PluginManagerFixture,
    "A plugin compiled with other settings has a plain reason, and "
    "the settings in the details",
    "[Plugins]")
{
    auto values               = InMemoryPluginLoader::buildValues();
    values["standardLibrary"] = "libc++";
    values["compiler"]        = "Clang 20.1.0";
    loader.addPlugin("/plugins", "com.acme.a", {}, values);

    const auto manager = createManager();

    const auto plugin = record(*manager, "com.acme.a");
    REQUIRE(plugin.state == PluginState::Incompatible);
    REQUIRE(plugin.reason ==
            "Compiled with other settings than this application");
    REQUIRE(plugin.details ==
            QStringList{"C++ standard library: libc++ instead of libstdc++"});
    REQUIRE(logger->hasErrorMentioning(
        "C++ standard library: expected libstdc++, found libc++"));
    REQUIRE(logger->hasErrorMentioning("Clang 20.1.0"));
    REQUIRE(logger->hasErrorMentioning("GNU 15.2.0"));
}

TEST_CASE_METHOD(
    PluginManagerFixture,
    "A plugin built for another Plugin API Version is Incompatible and not run",
    "[Plugins]")
{
    auto values                = InMemoryPluginLoader::buildValues();
    values["pluginApiVersion"] = "3";
    values["qt"]               = "6.5.0";
    loader.addPlugin("/plugins", "com.acme.a", {}, values);

    const auto manager = createManager();
    manager->startPlugins();

    const auto plugin = record(*manager, "com.acme.a");
    REQUIRE(plugin.state == PluginState::Incompatible);
    REQUIRE(plugin.reason ==
            "Built for MyApplication plugin API 3, this version needs 4");
    REQUIRE(plugin.details ==
            QStringList{"Built for Qt 6.5.0, this application uses Qt 6.9.2"});
    REQUIRE(
        logger->hasErrorMentioning("Plugin API Version: expected 4, found 3"));
    REQUIRE(logger->hasErrorMentioning("Qt: expected 6.9.2, found 6.5.0"));
    REQUIRE(loader.events().empty());
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "Plugin API Versions are compared as texts", "[Plugins]")
{
    auto values                = InMemoryPluginLoader::buildValues();
    values["pluginApiVersion"] = "4.0";
    loader.addPlugin("/plugins", "com.acme.a", {}, values);

    REQUIRE(record(*createManager(), "com.acme.a").state ==
            PluginState::Incompatible);
}

TEST_CASE_METHOD(
    PluginManagerFixture,
    "A plugin built for another application is Incompatible and not run",
    "[Plugins]")
{
    auto values                = InMemoryPluginLoader::buildValues();
    values["applicationId"]    = "org.other.app";
    values["pluginApiVersion"] = "3";
    loader.addPlugin("/plugins", "com.acme.a", {}, values);

    const auto manager = createManager();
    manager->startPlugins();

    const auto plugin = record(*manager, "com.acme.a");
    REQUIRE(plugin.state == PluginState::Incompatible);
    REQUIRE(plugin.reason ==
            "Built for the application org.other.app, not for MyApplication");
    // The other application's Plugin API Version says nothing about this one.
    REQUIRE(plugin.details.isEmpty());
    REQUIRE(logger->hasErrorMentioning(
        "application ID: expected com.example.myapplication, found "
        "org.other.app"));
    REQUIRE(
        logger->hasErrorMentioning("Plugin API Version: expected 4, found 3"));
    REQUIRE(loader.events().empty());
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "An application without Plugin SDK info runs no plugins",
                 "[Plugins]")
{
    loader.addPlugin("/plugins", "com.acme.a");

    const auto manager = createManager({"/plugins"}, PluginSdkInfo{});
    manager->startPlugins();

    const auto plugin = record(*manager, "com.acme.a");
    REQUIRE(plugin.state == PluginState::Incompatible);
    REQUIRE(plugin.reason == "MyApplication isn't set up to run plugins");
    REQUIRE(logger->hasErrorMentioning("setPluginSdk"));
    REQUIRE(loader.events().empty());
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "A plugin without build values is Incompatible and not run",
                 "[Plugins]")
{
    loader.addPlugin("/plugins", "com.acme.a", {}, {});

    const auto manager = createManager();
    manager->startPlugins();

    const auto plugin = record(*manager, "com.acme.a");
    REQUIRE(plugin.state == PluginState::Incompatible);
    REQUIRE(plugin.reason ==
            "Doesn't tell which versions of aIDE and Qt it was built for");
    REQUIRE(plugin.details.isEmpty());
    REQUIRE(logger->hasErrorMentioning("com.acme.a"));
    REQUIRE(loader.events().empty());
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "Plugins start by Plugin ID and stop in reverse", "[Plugins]")
{
    loader.addPlugin("/plugins", "com.acme.b");
    loader.addPlugin("/plugins", "com.acme.a");
    const auto manager = createManager();

    manager->startPlugins();

    REQUIRE(record(*manager, "com.acme.a").state == PluginState::Running);
    REQUIRE(record(*manager, "com.acme.b").state == PluginState::Running);

    manager->stopPlugins();

    REQUIRE(record(*manager, "com.acme.a").state == PluginState::NotRunning);
    REQUIRE(loader.events() == Events{"load com.acme.a", "start com.acme.a",
                                      "load com.acme.b", "start com.acme.b",
                                      "stop com.acme.b", "destroy com.acme.b",
                                      "stop com.acme.a", "destroy com.acme.a"});
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "A running plugin is started and stopped only once",
                 "[Plugins]")
{
    loader.addPlugin("/plugins", "com.acme.a");
    const auto manager = createManager();

    manager->startPlugins();
    manager->startPlugins();
    manager->stopPlugins();
    manager->stopPlugins();

    REQUIRE(loader.events() == Events{"load com.acme.a", "start com.acme.a",
                                      "stop com.acme.a", "destroy com.acme.a"});
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "Destroying the plugin manager stops the running plugins",
                 "[Plugins]")
{
    loader.addPlugin("/plugins", "com.acme.a");
    auto manager = createManager();
    manager->startPlugins();

    manager.reset();

    REQUIRE(loader.events() == Events{"load com.acme.a", "start com.acme.a",
                                      "stop com.acme.a", "destroy com.acme.a"});
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "A plugin gets its descriptor, also until stop() returns",
                 "[Plugins]")
{
    const PluginContext* given{nullptr};
    std::vector<QString> names;
    loader.addPlugin(
        "/plugins", "com.acme.a",
        {.onConstruct = {},
         .onStart =
             [&](PluginContext& context) {
                 given = &context;
                 names.push_back(context.descriptor().name());
                 return PluginStartResult::success();
             },
         .onStop    = [&] { names.push_back(given->descriptor().name()); },
         .loadError = {}});
    const auto manager = createManager();

    manager->startPlugins();
    manager->stopPlugins();

    REQUIRE(names ==
            std::vector<QString>{"Name of com.acme.a", "Name of com.acme.a"});
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "A plugin that can't start is Failed and others carry on",
                 "[Plugins]")
{
    aide::test::InMemoryPlugin plugin;
    QString reason;
    Events failing;

    SECTION("when the library can't be loaded")
    {
        reason           = "libhelper.so: cannot open shared object file";
        plugin.loadError = reason;
        failing          = {"load com.acme.a"};
    }
    SECTION("when the constructor throws")
    {
        reason             = "no constructor";
        plugin.onConstruct = [] {
            throw std::runtime_error("no constructor");
        };
        failing = {"load com.acme.a"};
    }
    SECTION("when start() returns a failure")
    {
        reason         = "No license";
        plugin.onStart = [](PluginContext&) {
            return PluginStartResult::failure("No license");
        };
        failing = {"load com.acme.a", "start com.acme.a", "destroy com.acme.a"};
    }
    SECTION("when start() throws")
    {
        reason         = "no start";
        plugin.onStart = [](PluginContext&) -> PluginStartResult {
            throw std::runtime_error("no start");
        };
        failing = {"load com.acme.a", "start com.acme.a", "destroy com.acme.a"};
    }
    SECTION("when start() throws something other than a std::exception")
    {
        reason         = "unknown exception";
        plugin.onStart = [](PluginContext&) -> PluginStartResult {
            throw 1;
        };
        failing = {"load com.acme.a", "start com.acme.a", "destroy com.acme.a"};
    }

    loader.addPlugin("/plugins", "com.acme.a", plugin);
    loader.addPlugin("/plugins", "com.acme.b");
    const auto manager = createManager();
    manager->startPlugins();

    const auto failed = record(*manager, "com.acme.a");
    REQUIRE(failed.state == PluginState::Failed);
    REQUIRE(failed.reason == reason);
    REQUIRE(logger->hasErrorMentioning(reason.toStdString()));
    REQUIRE(record(*manager, "com.acme.b").state == PluginState::Running);

    // stop() is not called on a plugin that didn't start.
    failing.insert(failing.end(), {"load com.acme.b", "start com.acme.b"});
    REQUIRE(loader.events() == failing);
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "A plugin whose stop() throws is Failed and still destroyed",
                 "[Plugins]")
{
    aide::test::InMemoryPlugin plugin;
    plugin.onStop = [] {
        throw std::runtime_error("no stop");
    };
    loader.addPlugin("/plugins", "com.acme.a");
    loader.addPlugin("/plugins", "com.acme.b", plugin);
    const auto manager = createManager();

    manager->startPlugins();
    manager->stopPlugins();

    REQUIRE(record(*manager, "com.acme.b").state == PluginState::Failed);
    REQUIRE(record(*manager, "com.acme.b").reason == "no stop");
    REQUIRE(record(*manager, "com.acme.a").state == PluginState::NotRunning);
    REQUIRE(loader.events() == Events{"load com.acme.a", "start com.acme.a",
                                      "load com.acme.b", "start com.acme.b",
                                      "stop com.acme.b", "destroy com.acme.b",
                                      "stop com.acme.a", "destroy com.acme.a"});
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "The durations of start() and stop() are logged", "[Plugins]")
{
    loader.addPlugin("/plugins", "com.acme.a");
    const auto manager = createManager();

    manager->startPlugins();
    manager->stopPlugins();

    int durations{0};
    for (const auto& line : logger->lines()) {
        if (line.message.find("com.acme.a") != std::string::npos &&
            line.message.ends_with(" ms")) {
            ++durations;
        }
    }
    REQUIRE(durations == 2);
}
