#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <QJsonObject>
#include <QStringList>

#include <aide/hierarchicalid.hpp>
#include <aide/plugincontext.hpp>

#include "inmemorypluginloader.hpp"
#include "mocksettings.hpp"
#include "plugins/enabledchoices.hpp"
#include "plugins/pluginmanager.hpp"
#include "recordinglogger.hpp"

using aide::HierarchicalId;
using aide::PluginContext;
using aide::PluginDescriptor;
using aide::PluginId;
using aide::PluginListInterface;
using aide::PluginRecord;
using aide::PluginRules;
using aide::PluginSdkInfo;
using aide::PluginStartResult;
using aide::PluginState;
using aide::core::EnabledChoices;
using aide::core::PluginManager;
using aide::core::RunningApplication;
using aide::test::InMemoryPlugin;
using aide::test::InMemoryPluginLoader;
using aide::test::MockSettings;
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
                rules, EnabledChoices{settings}, logger);
        }

        // The first plugin with the given ID; fails the test if there is none.
        static PluginRecord record(const PluginManager& manager,
                                   const QString& id)
        {
            const auto plugin = manager.plugin(PluginId{id});
            if (plugin) { return *plugin; }
            FAIL("no plugin " << id.toStdString());
            throw std::logic_error("unreachable");
        }

        static aide::PluginFilter refuse(const QString& id)
        {
            return [id](const PluginDescriptor& descriptor)
                       -> std::optional<QString> {
                if (descriptor.id() == PluginId{id}) { return "Not licensed"; }
                return std::nullopt;
            };
        }

        InMemoryPluginLoader loader;
        PluginRules rules;
        MockSettings settings;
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
                 "A plugin with an unusable descriptor is Invalid and not run",
                 "[Plugins]")
{
    auto metadata = InMemoryPluginLoader::metadata("com.acme.a");
    auto fields   = metadata["descriptor"].toObject();
    fields.remove("vendor");
    fields["version"]      = "1.0";
    metadata["descriptor"] = fields;
    loader.addLibrary("/plugins", "com.acme.a", metadata);
    loader.addPlugin("/plugins", "com.acme.good");

    const auto manager = createManager();
    static_cast<void>(manager->startPlugins());

    REQUIRE(manager->plugins().size() == 2);
    const auto plugin = record(*manager, "com.acme.a");
    REQUIRE(plugin.state == PluginState::Invalid);
    REQUIRE(plugin.displayName() == "Name of com.acme.a");
    REQUIRE(plugin.reason == "Its Plugin Descriptor has no valid \"version\"");
    REQUIRE(plugin.details ==
            QStringList{"Its Plugin Descriptor has no valid \"vendor\""});
    REQUIRE(logger->hasErrorMentioning("/plugins/com.acme.a/com.acme.a"));
    REQUIRE(logger->hasErrorMentioning("\"version\" is malformed: \"1.0\""));
    REQUIRE(logger->hasErrorMentioning("\"vendor\" is missing"));
    REQUIRE(loader.events() ==
            Events{"load com.acme.good", "start com.acme.good"});
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "An Invalid plugin without a name is listed by file name",
                 "[Plugins]")
{
    loader.addLibrary("/plugins", "broken.so", {});

    const auto plugins = createManager()->plugins();

    REQUIRE(plugins.size() == 1);
    REQUIRE(plugins.front().state == PluginState::Invalid);
    REQUIRE(plugins.front().displayName() == "broken.so");
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "Malformed optional and unknown descriptor fields are logged "
                 "and the plugin runs",
                 "[Plugins]")
{
    auto metadata          = InMemoryPluginLoader::metadata("com.acme.a");
    auto fields            = metadata["descriptor"].toObject();
    fields["docsUrl"]      = "ftp://acme.example";
    fields["icon"]         = "plugin.svg";
    metadata["descriptor"] = fields;
    loader.addLibrary("/plugins", "com.acme.a", metadata);

    const auto manager = createManager();
    static_cast<void>(manager->startPlugins());

    REQUIRE(record(*manager, "com.acme.a").state == PluginState::Running);
    REQUIRE(logger->hasWarningMentioning("docsUrl"));
    REQUIRE_FALSE(logger->hasWarningMentioning("icon"));
    REQUIRE(logger->hasDebugMentioning("icon"));
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "A plugin with a newer descriptor format is Incompatible",
                 "[Plugins]")
{
    auto metadata      = InMemoryPluginLoader::metadata("com.acme.a");
    metadata["format"] = 2;

    SECTION("whatever it was built for")
    {
        loader.addLibrary("/plugins", "com.acme.a", metadata);
        const auto manager = createManager();
        static_cast<void>(manager->startPlugins());

        const auto plugin = record(*manager, "com.acme.a");
        REQUIRE(plugin.state == PluginState::Incompatible);
        REQUIRE(plugin.reason == "Needs a newer version of aIDE");
        REQUIRE(plugin.details.isEmpty());
        REQUIRE(logger->hasErrorMentioning("descriptor format 2"));
    }
    SECTION("and a difference in the build values tells more")
    {
        auto values             = InMemoryPluginLoader::buildValues();
        values["aide"]          = "9.0.0";
        metadata["buildValues"] = values;
        loader.addLibrary("/plugins", "com.acme.a", metadata);
        const auto manager = createManager();
        static_cast<void>(manager->startPlugins());

        const auto plugin = record(*manager, "com.acme.a");
        REQUIRE(plugin.state == PluginState::Incompatible);
        REQUIRE(plugin.reason ==
                "Built for aIDE 9.0.0, this application uses aIDE 0.4.0");
        REQUIRE(plugin.details == QStringList{"Needs a newer version of aIDE"});
    }

    REQUIRE(loader.events().empty());
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "Two plugin libraries in one folder are both Invalid",
                 "[Plugins]")
{
    loader.addLibrary("/plugins", "old.so",
                      InMemoryPluginLoader::metadata("com.acme.old"), {},
                      "shared");
    loader.addLibrary("/plugins", "new.so",
                      InMemoryPluginLoader::metadata("com.acme.new"), {},
                      "shared");
    loader.addPlugin("/plugins", "com.acme.alone");

    const auto manager = createManager();
    static_cast<void>(manager->startPlugins());

    for (const auto* id : {"com.acme.old", "com.acme.new"}) {
        const auto plugin = record(*manager, id);
        REQUIRE(plugin.state == PluginState::Invalid);
        REQUIRE(plugin.reason ==
                "Its folder holds more than one plugin: old.so, new.so");
    }
    REQUIRE(logger->hasErrorMentioning("/plugins/shared/old.so"));
    REQUIRE(logger->hasErrorMentioning("/plugins/shared/new.so"));
    REQUIRE(loader.events() ==
            Events{"load com.acme.alone", "start com.acme.alone"});
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "Libraries lying directly in an Install Location are logged",
                 "[Plugins]")
{
    loader.addMisplacedLibrary("/plugins", "/plugins/lost.so");

    REQUIRE(createManager()->plugins().empty());

    REQUIRE(logger->hasWarningMentioning("/plugins/lost.so"));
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
    static_cast<void>(manager->startPlugins());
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
    static_cast<void>(manager->startPlugins());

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
    static_cast<void>(manager->startPlugins());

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
    static_cast<void>(manager->startPlugins());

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
    static_cast<void>(manager->startPlugins());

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

    static_cast<void>(manager->startPlugins());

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

    static_cast<void>(manager->startPlugins());
    static_cast<void>(manager->startPlugins());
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
    static_cast<void>(manager->startPlugins());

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

    static_cast<void>(manager->startPlugins());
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
    static_cast<void>(manager->startPlugins());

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

    static_cast<void>(manager->startPlugins());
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

    static_cast<void>(manager->startPlugins());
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

TEST_CASE_METHOD(PluginManagerFixture,
                 "A plugin the client disabled by default doesn't run",
                 "[Plugins]")
{
    loader.addPlugin("/plugins", "com.acme.a");
    loader.addPlugin("/plugins", "com.acme.b");
    rules.disabledByDefault = {PluginId{"com.acme.a"}};

    const auto manager = createManager();
    REQUIRE(manager->startPlugins().empty());

    const auto disabled = record(*manager, "com.acme.a");
    REQUIRE_FALSE(disabled.enabled);
    REQUIRE(disabled.state == PluginState::NotRunning);
    REQUIRE(disabled.reason.isEmpty());
    REQUIRE(record(*manager, "com.acme.b").enabled);
    REQUIRE(loader.events() == Events{"load com.acme.b", "start com.acme.b"});
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "The user's Enabled Choice wins over the client's default",
                 "[Plugins]")
{
    loader.addPlugin("/plugins", "com.acme.a");
    loader.addPlugin("/plugins", "com.acme.b");
    rules.disabledByDefault = {PluginId{"com.acme.a"}};
    settings.setValue(HierarchicalId("PluginChoices")("com.acme.a"), true);
    settings.setValue(HierarchicalId("PluginChoices")("com.acme.b"), false);

    const auto manager = createManager();
    static_cast<void>(manager->startPlugins());

    REQUIRE(record(*manager, "com.acme.a").enabled);
    REQUIRE_FALSE(record(*manager, "com.acme.b").enabled);
    REQUIRE(loader.events() == Events{"load com.acme.a", "start com.acme.a"});
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "Running plugins saves no Enabled Choice", "[Plugins]")
{
    loader.addPlugin("/plugins", "com.acme.a");
    loader.addPlugin("/plugins", "com.acme.b");
    rules.disabledByDefault = {PluginId{"com.acme.b"}};
    rules.required          = {PluginId{"com.acme.a"}};

    const auto manager = createManager();
    static_cast<void>(manager->startPlugins());
    manager->stopPlugins();

    const EnabledChoices choices{settings};
    REQUIRE_FALSE(choices.choice(PluginId{"com.acme.a"}).has_value());
    REQUIRE_FALSE(choices.choice(PluginId{"com.acme.b"}).has_value());
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "A Required Plugin runs whatever the user chose", "[Plugins]")
{
    loader.addPlugin("/plugins", "com.acme.a");
    rules.required = {PluginId{"com.acme.a"}};
    settings.setValue(HierarchicalId("PluginChoices")("com.acme.a"), false);

    const auto manager = createManager();
    REQUIRE(manager->startPlugins().empty());

    const auto plugin = record(*manager, "com.acme.a");
    REQUIRE(plugin.state == PluginState::Running);
    REQUIRE(plugin.required);
    // The choice is kept for when the plugin isn't required any more.
    REQUIRE_FALSE(plugin.enabled);
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "Requiring a plugin wins over disabling it by default",
                 "[Plugins]")
{
    loader.addPlugin("/plugins", "com.acme.a");
    rules.required          = {PluginId{"com.acme.a"}};
    rules.disabledByDefault = {PluginId{"com.acme.a"}};

    const auto manager = createManager();
    static_cast<void>(manager->startPlugins());

    REQUIRE(record(*manager, "com.acme.a").state == PluginState::Running);
    REQUIRE(record(*manager, "com.acme.a").enabled);
    REQUIRE(logger->hasWarningMentioning("com.acme.a"));
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "Required Plugins that aren't running are returned with the "
                 "reason",
                 "[Plugins]")
{
    aide::test::InMemoryPlugin failing;
    failing.loadError = "No such symbol";
    loader.addPlugin("/plugins", "com.acme.failing", failing);
    loader.addPlugin("/plugins", "com.acme.incompatible", {}, {});
    loader.addPlugin("/plugins", "com.acme.running");
    loader.addPlugin("/plugins", "com.acme.other", failing);
    rules.required = {
        PluginId{"com.acme.failing"}, PluginId{"com.acme.incompatible"},
        PluginId{"com.acme.missing"}, PluginId{"com.acme.running"}};

    const auto notRunning = createManager()->startPlugins();

    REQUIRE(notRunning.size() == 3);
    REQUIRE(notRunning[0].descriptor.id() == PluginId{"com.acme.failing"});
    REQUIRE(notRunning[0].state == PluginState::Failed);
    REQUIRE(notRunning[0].reason == "No such symbol");
    REQUIRE(notRunning[1].descriptor.id() == PluginId{"com.acme.incompatible"});
    REQUIRE(notRunning[1].state == PluginState::Incompatible);
    REQUIRE_FALSE(notRunning[1].reason.isEmpty());
    REQUIRE(notRunning[2].descriptor.id() == PluginId{"com.acme.missing"});
    REQUIRE(notRunning[2].reason == "Not installed");
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "Only missing plugins that are required are listed",
                 "[Plugins]")
{
    rules.required          = {PluginId{"com.acme.required"}};
    rules.disabledByDefault = {PluginId{"com.acme.disabled"}};
    settings.setValue(HierarchicalId("PluginChoices")("com.acme.chosen"), true);

    const auto manager = createManager();

    REQUIRE(manager->plugins().size() == 1);
    const auto missing = record(*manager, "com.acme.required");
    REQUIRE(missing.required);
    REQUIRE(missing.state == PluginState::NotRunning);
    REQUIRE(missing.libraryPath.isEmpty());
    REQUIRE(missing.displayName() == "com.acme.required");
    REQUIRE_FALSE(manager->plugin(PluginId{"com.acme.chosen"}).has_value());
    REQUIRE(logger->hasErrorMentioning("com.acme.required"));
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "A plugin the client's filter refuses is Incompatible with "
                 "the client's reason",
                 "[Plugins]")
{
    loader.addPlugin("/plugins", "com.acme.a");
    loader.addPlugin("/plugins", "com.acme.b");
    rules.filter = refuse("com.acme.a");

    const auto manager = createManager();
    static_cast<void>(manager->startPlugins());

    const auto refused = record(*manager, "com.acme.a");
    REQUIRE(refused.state == PluginState::Incompatible);
    REQUIRE(refused.reason == "Not licensed");
    REQUIRE(loader.events() == Events{"load com.acme.b", "start com.acme.b"});
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "The client's filter can't refuse a Required Plugin",
                 "[Plugins]")
{
    loader.addPlugin("/plugins", "com.acme.a");
    rules.filter   = refuse("com.acme.a");
    rules.required = {PluginId{"com.acme.a"}};

    const auto manager = createManager();
    REQUIRE(manager->startPlugins().empty());

    REQUIRE(record(*manager, "com.acme.a").state == PluginState::Running);
    REQUIRE(logger->hasErrorMentioning("Not licensed"));
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "The client's filter sees only valid, compatible plugins",
                 "[Plugins]")
{
    loader.addPlugin("/plugins", "com.acme.good");
    loader.addPlugin("/plugins", "com.acme.incompatible", {}, {});
    loader.addLibrary("/plugins", "invalid.so", {});
    std::vector<QString> seen;
    rules.filter =
        [&seen](const PluginDescriptor& descriptor) -> std::optional<QString> {
        seen.push_back(descriptor.id().value());
        return std::nullopt;
    };

    const auto manager = createManager();

    REQUIRE(seen == std::vector<QString>{"com.acme.good"});
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "Each change of a Plugin State is signalled", "[Plugins]")
{
    aide::test::InMemoryPlugin failing;
    failing.loadError = "No such symbol";
    loader.addPlugin("/plugins", "com.acme.a", failing);
    loader.addPlugin("/plugins", "com.acme.b");
    const auto manager = createManager();
    std::vector<std::pair<QString, PluginState>> changes;
    QObject::connect(manager.get(), &PluginListInterface::pluginStateChanged,
                     manager.get(), [&](const PluginId& id) {
                         changes.emplace_back(
                             id.value(), record(*manager, id.value()).state);
                     });

    static_cast<void>(manager->startPlugins());
    REQUIRE(changes == std::vector<std::pair<QString, PluginState>>{
                           {"com.acme.a", PluginState::Failed},
                           {"com.acme.b", PluginState::Running}});

    changes.clear();
    manager->stopPlugins();
    // cppcheck-suppress knownConditionTrueFalse
    REQUIRE(changes == std::vector<std::pair<QString, PluginState>>{
                           {"com.acme.b", PluginState::NotRunning}});
}

TEST_CASE_METHOD(PluginManagerFixture, "A plugin is found by its Plugin ID",
                 "[Plugins]")
{
    loader.addPlugin("/plugins", "com.acme.a");
    loader.addLibrary("/plugins", "invalid.so", {});

    const auto manager = createManager();

    REQUIRE(record(*manager, "com.acme.a").libraryPath ==
            "/plugins/com.acme.a/com.acme.a");
    REQUIRE_FALSE(manager->plugin(PluginId{"com.acme.b"}).has_value());
    // Not the invalid plugin, which has no ID.
    REQUIRE_FALSE(manager->plugin(PluginId{}).has_value());
}

namespace
{
    // Installs copies of one plugin, all named "com.acme.a".
    struct DuplicatesFixture : PluginManagerFixture
    {
        void addCopy(const QString& location, const QString& folder = {})
        {
            loader.addLibrary(location, "com.acme.a",
                              InMemoryPluginLoader::metadata("com.acme.a"), {},
                              folder);
        }

        void addIncompatibleCopy(const QString& location)
        {
            loader.addPlugin(location, "com.acme.a", {}, {});
        }

        // The library paths of the listed plugins.
        static QStringList paths(const PluginManager& manager)
        {
            QStringList result;
            for (const auto& plugin : manager.plugins()) {
                result.append(plugin.libraryPath);
            }
            return result;
        }
    };
} // namespace

TEST_CASE_METHOD(DuplicatesFixture,
                 "Of a plugin in several Install Locations the first copy is "
                 "used",
                 "[Plugins]")
{
    addCopy("/first");
    addCopy("/second");

    const auto manager = createManager({"/first", "/second"});
    static_cast<void>(manager->startPlugins());

    REQUIRE(paths(*manager) == QStringList{"/first/com.acme.a/com.acme.a"});
    REQUIRE(logger->hasInfoMentioning("/second/com.acme.a/com.acme.a"));
    REQUIRE(loader.events() == Events{"load com.acme.a", "start com.acme.a"});
}

TEST_CASE_METHOD(DuplicatesFixture,
                 "A usable copy wins over an unusable one before it",
                 "[Plugins]")
{
    SECTION("that is incompatible")
    {
        addIncompatibleCopy("/first");
    }
    SECTION("that the client's filter refuses")
    {
        addCopy("/first");
        rules.filter =
            [first = true](
                const PluginDescriptor&) mutable -> std::optional<QString> {
            return std::exchange(first, false) ? std::optional<QString>{"Old"}
                                               : std::nullopt;
        };
    }
    addCopy("/second");
    addIncompatibleCopy("/third");

    const auto manager = createManager({"/first", "/second", "/third"});
    static_cast<void>(manager->startPlugins());

    REQUIRE(paths(*manager) == QStringList{"/second/com.acme.a/com.acme.a"});
    REQUIRE(record(*manager, "com.acme.a").state == PluginState::Running);
    REQUIRE(logger->hasInfoMentioning("/first/com.acme.a/com.acme.a"));
    REQUIRE(logger->hasInfoMentioning("/third/com.acme.a/com.acme.a"));
}

TEST_CASE_METHOD(DuplicatesFixture,
                 "If no copy of a plugin is usable the first one is listed",
                 "[Plugins]")
{
    addIncompatibleCopy("/first");
    addIncompatibleCopy("/second");

    const auto manager = createManager({"/first", "/second"});

    REQUIRE(paths(*manager) == QStringList{"/first/com.acme.a/com.acme.a"});
    REQUIRE(record(*manager, "com.acme.a").state == PluginState::Incompatible);
    REQUIRE_FALSE(record(*manager, "com.acme.a").reason.isEmpty());
    REQUIRE(logger->hasInfoMentioning("/second/com.acme.a/com.acme.a"));
}

TEST_CASE_METHOD(DuplicatesFixture,
                 "Copies of a plugin in one Install Location are both Invalid",
                 "[Plugins]")
{
    addCopy("/first", "new");
    addCopy("/first", "old");

    const auto manager = createManager({"/first"});
    static_cast<void>(manager->startPlugins());

    const auto plugins = manager->plugins();
    REQUIRE(plugins.size() == 2);
    for (const auto& plugin : plugins) {
        REQUIRE(plugin.state == PluginState::Invalid);
        REQUIRE(plugin.reason == "Installed more than once: new, old");
    }
    REQUIRE(logger->hasErrorMentioning("/first/new, /first/old"));
    REQUIRE(loader.events().empty());
}

TEST_CASE_METHOD(DuplicatesFixture,
                 "A usable copy wins over two in one Install Location before "
                 "it",
                 "[Plugins]")
{
    addCopy("/first", "new");
    addCopy("/first", "old");
    addCopy("/second");

    const auto manager = createManager({"/first", "/second"});
    static_cast<void>(manager->startPlugins());

    REQUIRE(paths(*manager) == QStringList{"/second/com.acme.a/com.acme.a"});
    REQUIRE(record(*manager, "com.acme.a").state == PluginState::Running);
}

TEST_CASE_METHOD(DuplicatesFixture,
                 "Plugins without a Plugin ID aren't copies of each other",
                 "[Plugins]")
{
    loader.addLibrary("/first", "a.so", {});
    loader.addLibrary("/first", "b.so", {});
    loader.addLibrary("/second", "c.so", {});

    REQUIRE(createManager({"/first", "/second"})->plugins().size() == 3);
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "Malformed Plugin IDs from the client are ignored with a "
                 "warning",
                 "[Plugins]")
{
    rules.required          = {PluginId{"Not An ID"}};
    rules.disabledByDefault = {PluginId{"single"}};

    const auto manager = createManager();

    REQUIRE(manager->startPlugins().empty());
    REQUIRE(manager->plugins().empty());
    REQUIRE(logger->hasWarningMentioning("Not An ID"));
    REQUIRE(logger->hasWarningMentioning("single"));
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "Starting the plugins again while they start does nothing",
                 "[Plugins]")
{
    PluginManager* starting{nullptr};
    bool requested{false};
    aide::test::InMemoryPlugin plugin;
    // As from a slot that runs in the event loop of a plugin's dialog.
    plugin.onStart = [&](PluginContext&) {
        requested = starting->wasStartRequested();
        if (requested) { static_cast<void>(starting->startPlugins()); }
        return PluginStartResult::success();
    };
    loader.addPlugin("/plugins", "com.acme.a", plugin);
    loader.addPlugin("/plugins", "com.acme.b");
    const auto manager = createManager();
    starting           = manager.get();
    REQUIRE_FALSE(manager->wasStartRequested());

    REQUIRE(manager->startPlugins().empty());

    REQUIRE(requested);
    REQUIRE(loader.events() == Events{"load com.acme.a", "start com.acme.a",
                                      "load com.acme.b", "start com.acme.b"});
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "Plugins that were stopped don't start again", "[Plugins]")
{
    loader.addPlugin("/plugins", "com.acme.a");
    const auto manager = createManager();
    static_cast<void>(manager->startPlugins());
    manager->stopPlugins();

    static_cast<void>(manager->startPlugins());

    REQUIRE(record(*manager, "com.acme.a").state == PluginState::NotRunning);
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "A plugin that brings a library of the application runs with "
                 "a warning",
                 "[Plugins]")
{
    loader.addPlugin("/plugins", "com.acme.a");
    loader.addNeighbour("/plugins", "com.acme.a", "libfmt.so.12");
    loader.addNeighbour("/plugins", "com.acme.a", "libacme.so");

    const auto manager = createManager();
    static_cast<void>(manager->startPlugins());

    REQUIRE(record(*manager, "com.acme.a").state == PluginState::Running);
    REQUIRE(logger->hasWarningMentioning("/plugins/com.acme.a/com.acme.a"));
    REQUIRE(logger->hasWarningMentioning("libfmt.so.12"));
    REQUIRE_FALSE(logger->hasWarningMentioning("libacme.so"));
}

TEST_CASE_METHOD(
    PluginManagerFixture,
    "A plugin that brings its own libraries runs without a warning",
    "[Plugins]")
{
    loader.addPlugin("/plugins", "com.acme.a");
    loader.addNeighbour("/plugins", "com.acme.a", "libacme.so");

    const auto manager = createManager();
    static_cast<void>(manager->startPlugins());

    REQUIRE(record(*manager, "com.acme.a").state == PluginState::Running);
    REQUIRE_FALSE(logger->hasWarning());
}

TEST_CASE_METHOD(PluginManagerFixture,
                 "A plugin the system refuses to load is Failed with the "
                 "system's text",
                 "[Plugins]")
{
    // What macOS says if library validation refuses a library, put together
    // from the sources of Qt and dyld; the part after "process:" is reported.
    const QString refusal{
        "Cannot load library /plugins/com.acme.a/com.acme.a.dylib: "
        "dlopen(/plugins/com.acme.a/com.acme.a.dylib, 0x0085): code signature "
        "in <4C4C44B6-5555-3144-A1B0-0F2D4F4F4F4F> "
        "'/plugins/com.acme.a/com.acme.a.dylib' not valid for use in process: "
        "mapping process and mapped file (non-platform) have different Team "
        "IDs"};
    InMemoryPlugin plugin;
    plugin.loadError = refusal;
    loader.addPlugin("/plugins", "com.acme.a", plugin);
    loader.addPlugin("/plugins", "com.acme.b");

    const auto manager = createManager();
    static_cast<void>(manager->startPlugins());

    const auto refused = record(*manager, "com.acme.a");
    REQUIRE(refused.state == PluginState::Failed);
    REQUIRE(refused.reason == refusal);
    REQUIRE(logger->hasErrorMentioning("not valid for use in process"));
    REQUIRE(record(*manager, "com.acme.b").state == PluginState::Running);
}
