#include <algorithm>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <QJsonArray>
#include <QJsonObject>
#include <QString>

#include <aide/closecheckregistryinterface.hpp>
#include <aide/plugincontext.hpp>
#include <aide/pluginid.hpp>
#include <aide/pluginrecord.hpp>
#include <aide/serviceid.hpp>
#include <aide/servicesinterface.hpp>
#include <initializer_list>

#include "inmemorypluginloader.hpp"
#include "pluginmanagerfixture.hpp"
#include "plugins/enabledchoices.hpp"
#include "plugins/pluginmanager.hpp"

using aide::CloseCheckAnswer;
using aide::PluginContext;
using aide::PluginId;
using aide::PluginRecord;
using aide::PluginStartResult;
using aide::PluginState;
using aide::ServiceId;
using aide::core::EnabledChoices;
using aide::test::InMemoryPlugin;
using aide::test::InMemoryPluginLoader;
using aide::test::PluginManagerFixture;

using Events = std::vector<std::string>;

namespace
{
    // A required dependency on the plugin, of at least that version if one
    // is given.
    QJsonObject needs(const QString& id, const QString& version = {})
    {
        QJsonObject entry{{"id", id}};
        if (!version.isEmpty()) { entry["version"] = version; }
        return entry;
    }

    QJsonObject optionallyNeeds(const QString& id, const QString& version = {})
    {
        auto entry        = needs(id, version);
        entry["optional"] = true;
        return entry;
    }

    // The descriptor fields that declare the dependencies.
    QJsonObject dependingOn(std::initializer_list<QJsonObject> entries)
    {
        QJsonArray array;
        for (const auto& entry : entries) {
            array.append(entry);
        }
        return {{"dependencies", array}};
    }

    InMemoryPlugin failingToStart()
    {
        InMemoryPlugin plugin;
        plugin.onStart = [](PluginContext&) {
            return PluginStartResult::failure("Broken");
        };
        return plugin;
    }

    // A Service of com.acme.z.
    class Counter
    {
    public:
        static constexpr ServiceId serviceId{"com.acme.z.counter", 1};

        virtual ~Counter() = default;
    };

    struct DependenciesFixture : PluginManagerFixture
    {
        // The starts and stops among the loader's events.
        [[nodiscard]] Events startsAndStops() const
        {
            Events result;
            for (const auto& event : loader.events()) {
                if (event.starts_with("start ") || event.starts_with("stop ")) {
                    result.push_back(event);
                }
            }
            return result;
        }

        // The Plugin IDs of the records.
        static std::vector<QString> idsOf(
            const std::vector<PluginRecord>& records)
        {
            std::vector<QString> ids;
            ids.reserve(records.size());
            for (const auto& record : records) {
                ids.push_back(record.descriptor.id().value());
            }
            return ids;
        }

        void disable(const QString& id)
        {
            EnabledChoices{settings}.save(PluginId{id}, false);
        }

        // com.acme.z, which publishes counter in start().
        void addPublisher(const QJsonObject& fields = {})
        {
            InMemoryPlugin plugin;
            plugin.onStart = [this](PluginContext& given) {
                given.services().publish<Counter>(counter);
                return PluginStartResult::success();
            };
            loader.addPluginWithFields("/plugins", "com.acme.z", fields,
                                       std::move(plugin));
        }

        // com.acme.a with the fields, which notes in found what it finds of
        // com.acme.z.
        void addFinder(const QJsonObject& fields)
        {
            InMemoryPlugin plugin;
            plugin.onStart = [this](PluginContext& given) {
                finderContext = &given;
                found         = given.services().find<Counter>();
                return PluginStartResult::success();
            };
            loader.addPluginWithFields("/plugins", "com.acme.a", fields,
                                       std::move(plugin));
        }

        Counter counter;
        Counter* found{nullptr};
        // Of com.acme.a while it runs.
        PluginContext* finderContext{nullptr};
    };
} // namespace

TEST_CASE_METHOD(DependenciesFixture,
                 "Plugins start in dependency order, ties broken by Plugin ID, "
                 "and stop in exact reverse",
                 "[Plugins][Dependencies]")
{
    loader.addPluginWithFields("/plugins", "com.acme.a",
                               dependingOn({needs("com.acme.c")}));
    loader.addPlugin("/plugins", "com.acme.b");
    loader.addPluginWithFields("/plugins", "com.acme.c",
                               dependingOn({needs("com.acme.d")}));
    loader.addPlugin("/plugins", "com.acme.d");
    const auto manager = createManager();

    REQUIRE(manager->startPlugins().empty());
    manager->stopPlugins();

    REQUIRE(startsAndStops() == Events{"start com.acme.b", "start com.acme.d",
                                       "start com.acme.c", "start com.acme.a",
                                       "stop com.acme.a", "stop com.acme.c",
                                       "stop com.acme.d", "stop com.acme.b"});
}

TEST_CASE_METHOD(DependenciesFixture,
                 "A plugin whose required dependency isn't installed is not "
                 "loaded",
                 "[Plugins][Dependencies]")
{
    loader.addPluginWithFields("/plugins", "com.acme.a",
                               dependingOn({needs("com.acme.core")}));
    const auto manager = createManager();

    static_cast<void>(manager->startPlugins());

    const auto plugin = record(*manager, "com.acme.a");
    REQUIRE(plugin.state == PluginState::NotRunning);
    REQUIRE(plugin.reason == "Needs com.acme.core, which isn't installed");
    REQUIRE(plugin.enabled);
    REQUIRE(loader.events().empty());
    REQUIRE(idsOf(manager->unexpectedlyNotRunning()) ==
            std::vector<QString>{"com.acme.a"});
}

TEST_CASE_METHOD(DependenciesFixture,
                 "A plugin whose required dependency can't run names it",
                 "[Plugins][Dependencies]")
{
    QString expected;
    SECTION("because it failed")
    {
        loader.addPlugin("/plugins", "com.acme.b", failingToStart());
        expected = "Needs Name of com.acme.b, which failed";
    }
    SECTION("because it is incompatible")
    {
        auto values                = InMemoryPluginLoader::buildValues();
        values["pluginApiVersion"] = "3";
        loader.addPlugin("/plugins", "com.acme.b", {}, values);
        expected = "Needs Name of com.acme.b, which is incompatible";
    }
    SECTION("because it is invalid")
    {
        loader.addPluginWithFields("/plugins", "com.acme.b", {{"vendor", " "}});
        expected = "Needs Name of com.acme.b, which is invalid";
    }
    SECTION("because its own dependency is missing")
    {
        loader.addPluginWithFields("/plugins", "com.acme.b",
                                   dependingOn({needs("com.acme.core")}));
        expected = "Needs Name of com.acme.b, which isn't running";
    }
    loader.addPluginWithFields("/plugins", "com.acme.a",
                               dependingOn({needs("com.acme.b")}));
    const auto manager = createManager();

    static_cast<void>(manager->startPlugins());

    const auto plugin = record(*manager, "com.acme.a");
    REQUIRE(plugin.state == PluginState::NotRunning);
    REQUIRE(plugin.reason == expected);
    REQUIRE(plugin.enabled);
    REQUIRE(std::ranges::count(loader.events(), "load com.acme.a") == 0);
    const auto unexpected = idsOf(manager->unexpectedlyNotRunning());
    REQUIRE(std::ranges::find(unexpected, QString{"com.acme.a"}) !=
            unexpected.end());
}

TEST_CASE_METHOD(DependenciesFixture,
                 "A plugin whose required dependency has the wrong version is "
                 "not loaded",
                 "[Plugins][Dependencies]")
{
    QString minimum;
    QString expected;
    SECTION("an older one")
    {
        minimum  = "1.3.0";
        expected = "Needs Name of com.acme.b ≥ 1.3.0, found 1.2.3";
    }
    SECTION("another major version")
    {
        minimum  = "0.9.0";
        expected = "Needs Name of com.acme.b ≥ 0.9.0 and < 1.0.0, found 1.2.3";
    }
    loader.addPlugin("/plugins", "com.acme.b");
    loader.addPluginWithFields("/plugins", "com.acme.a",
                               dependingOn({needs("com.acme.b", minimum)}));
    const auto manager = createManager();

    static_cast<void>(manager->startPlugins());

    REQUIRE(record(*manager, "com.acme.a").state == PluginState::NotRunning);
    REQUIRE(record(*manager, "com.acme.a").reason == expected);
    REQUIRE(record(*manager, "com.acme.b").state == PluginState::Running);
    REQUIRE(manager->unexpectedlyNotRunning().size() == 1);
}

TEST_CASE_METHOD(DependenciesFixture,
                 "A plugin whose dependency the user disabled is not loaded, "
                 "which isn't news",
                 "[Plugins][Dependencies]")
{
    disable("com.acme.c");
    loader.addPluginWithFields("/plugins", "com.acme.a",
                               dependingOn({needs("com.acme.b")}));
    loader.addPluginWithFields("/plugins", "com.acme.b",
                               dependingOn({needs("com.acme.c")}));
    loader.addPlugin("/plugins", "com.acme.c");
    const auto manager = createManager();

    REQUIRE(manager->startPlugins().empty());

    REQUIRE(record(*manager, "com.acme.b").reason ==
            "Needs Name of com.acme.c, which is disabled");
    REQUIRE(record(*manager, "com.acme.a").reason ==
            "Needs Name of com.acme.b, which isn't running");
    REQUIRE(record(*manager, "com.acme.a").enabled);
    REQUIRE(loader.events().empty());
    REQUIRE(manager->unexpectedlyNotRunning().empty());
}

TEST_CASE_METHOD(DependenciesFixture,
                 "A dependent starts at the next start once its dependency "
                 "runs",
                 "[Plugins][Dependencies]")
{
    disable("com.acme.b");
    loader.addPluginWithFields("/plugins", "com.acme.a",
                               dependingOn({needs("com.acme.b")}));
    loader.addPlugin("/plugins", "com.acme.b");
    static_cast<void>(createManager()->startPlugins());
    EnabledChoices{settings}.save(PluginId{"com.acme.b"}, true);

    const auto manager = createManager();
    static_cast<void>(manager->startPlugins());

    REQUIRE(record(*manager, "com.acme.a").state == PluginState::Running);
    REQUIRE(record(*manager, "com.acme.a").reason.isEmpty());
}

TEST_CASE_METHOD(DependenciesFixture,
                 "An optional dependency that runs starts first",
                 "[Plugins][Dependencies]")
{
    loader.addPluginWithFields("/plugins", "com.acme.a",
                               dependingOn({optionallyNeeds("com.acme.b")}));
    loader.addPlugin("/plugins", "com.acme.b");
    const auto manager = createManager();

    static_cast<void>(manager->startPlugins());

    REQUIRE(startsAndStops() == Events{"start com.acme.b", "start com.acme.a"});
}

TEST_CASE_METHOD(DependenciesFixture,
                 "A plugin starts without an optional dependency that can't "
                 "run",
                 "[Plugins][Dependencies]")
{
    // The setups take the fixture rather than capturing it: Catch2 builds
    // the table once, while each run gets a new fixture.
    using SetupFn              = std::function<void(DependenciesFixture&)>;
    const auto [reason, setup] = GENERATE(table<std::string_view, SetupFn>(
        {{"because it is missing",
          [](DependenciesFixture&) {
          }},
         {"because it is disabled",
          [](DependenciesFixture& fixture) {
              fixture.disable("com.acme.z");
              fixture.addPublisher();
          }},
         {"because it failed", [](DependenciesFixture& fixture) {
              fixture.loader.addPlugin("/plugins", "com.acme.z",
                                       failingToStart());
          }}}));

    CAPTURE(reason);
    setup(*this);

    addFinder(dependingOn({optionallyNeeds("com.acme.z")}));
    const auto manager = createManager();

    static_cast<void>(manager->startPlugins());

    REQUIRE(record(*manager, "com.acme.a").state == PluginState::Running);
    REQUIRE(found == nullptr);
}

TEST_CASE_METHOD(DependenciesFixture,
                 "An optional dependency out of range is not used, which is "
                 "logged",
                 "[Plugins][Dependencies]")
{
    addPublisher();
    addFinder(dependingOn({optionallyNeeds("com.acme.z", "2.0.0")}));
    const auto manager = createManager();

    static_cast<void>(manager->startPlugins());

    REQUIRE(record(*manager, "com.acme.a").state == PluginState::Running);
    REQUIRE(record(*manager, "com.acme.z").state == PluginState::Running);
    REQUIRE(found == nullptr);
    REQUIRE(logger->hasWarningMentioning(
        "Plugin com.acme.a starts without its optional dependency com.acme.z: "
        "it needs version 2.0.0 or a later 2.x, found 1.2.3"));
}

TEST_CASE_METHOD(DependenciesFixture,
                 "The members of a dependency cycle are Failed and not loaded",
                 "[Plugins][Dependencies]")
{
    loader.addPluginWithFields("/plugins", "com.acme.a",
                               dependingOn({needs("com.acme.b")}));
    loader.addPluginWithFields("/plugins", "com.acme.b",
                               dependingOn({optionallyNeeds("com.acme.a")}));
    loader.addPluginWithFields("/plugins", "com.acme.c",
                               dependingOn({needs("com.acme.a")}));
    loader.addPlugin("/plugins", "com.acme.d");
    const auto manager = createManager();

    static_cast<void>(manager->startPlugins());

    const auto first = record(*manager, "com.acme.a");
    REQUIRE(first.state == PluginState::Failed);
    REQUIRE(first.reason ==
            "Dependency cycle: Name of com.acme.a → Name of "
            "com.acme.b → Name of com.acme.a");
    REQUIRE(first.enabled);
    const auto second = record(*manager, "com.acme.b");
    REQUIRE(second.state == PluginState::Failed);
    REQUIRE(second.reason ==
            "Dependency cycle: Name of com.acme.b → Name of "
            "com.acme.a → Name of com.acme.b");
    REQUIRE(record(*manager, "com.acme.c").reason ==
            "Needs Name of com.acme.a, which failed");
    REQUIRE(loader.events() == Events{"load com.acme.d", "start com.acme.d"});
    REQUIRE(logger->hasErrorMentioning("Dependency cycle"));
}

TEST_CASE_METHOD(DependenciesFixture,
                 "A disabled plugin is no member of a dependency cycle",
                 "[Plugins][Dependencies]")
{
    disable("com.acme.b");
    loader.addPluginWithFields("/plugins", "com.acme.b",
                               dependingOn({needs("com.acme.a")}));

    SECTION("which keeps its required dependent from running")
    {
        loader.addPluginWithFields("/plugins", "com.acme.a",
                                   dependingOn({needs("com.acme.b")}));
        const auto manager = createManager();

        static_cast<void>(manager->startPlugins());

        const auto disabled = record(*manager, "com.acme.b");
        REQUIRE(disabled.state == PluginState::NotRunning);
        REQUIRE(disabled.reason.isEmpty());
        REQUIRE(record(*manager, "com.acme.a").reason ==
                "Needs Name of com.acme.b, which is disabled");
        REQUIRE(manager->unexpectedlyNotRunning().empty());
        REQUIRE_FALSE(logger->hasErrorMentioning("Dependency cycle"));
    }

    SECTION("whose optional dependent starts without it")
    {
        loader.addPluginWithFields(
            "/plugins", "com.acme.a",
            dependingOn({optionallyNeeds("com.acme.b")}));
        const auto manager = createManager();

        static_cast<void>(manager->startPlugins());

        REQUIRE(record(*manager, "com.acme.a").state == PluginState::Running);
        REQUIRE(record(*manager, "com.acme.b").state ==
                PluginState::NotRunning);
    }
}

TEST_CASE_METHOD(DependenciesFixture,
                 "A plugin finds another plugin's Services only if it depends "
                 "on it",
                 "[Plugins][Dependencies][Services]")
{
    addPublisher();

    SECTION("it doesn't, which logs the dependency to declare")
    {
        addFinder({});
        const auto manager = createManager();
        static_cast<void>(manager->startPlugins());

        // After com.acme.z started, which com.acme.a doesn't wait for.
        REQUIRE(finderContext->services().find<Counter>() == nullptr);
        REQUIRE(logger->hasWarningMentioning("com.acme.z.counter"));
        REQUIRE(
            logger->hasWarningMentioning("declare a dependency on com.acme.z"));
    }
    SECTION("required")
    {
        addFinder(dependingOn({needs("com.acme.z")}));
        static_cast<void>(createManager()->startPlugins());

        REQUIRE(found == &counter);
    }
    SECTION("optional")
    {
        addFinder(dependingOn({optionallyNeeds("com.acme.z")}));
        static_cast<void>(createManager()->startPlugins());

        REQUIRE(found == &counter);
    }
}

TEST_CASE_METHOD(DependenciesFixture,
                 "The required dependencies of a Required Plugin are required "
                 "too, transitively",
                 "[Plugins][Dependencies]")
{
    rules.required = {PluginId{"com.acme.r"}};
    disable("com.acme.e");
    loader.addPluginWithFields(
        "/plugins", "com.acme.r",
        dependingOn({needs("com.acme.d"), optionallyNeeds("com.acme.f")}));
    loader.addPluginWithFields("/plugins", "com.acme.d",
                               dependingOn({needs("com.acme.e")}));
    loader.addPlugin("/plugins", "com.acme.e");
    loader.addPlugin("/plugins", "com.acme.f");
    const auto manager = createManager();

    REQUIRE(manager->startPlugins().empty());

    const auto dependency = record(*manager, "com.acme.d");
    const auto transitive = record(*manager, "com.acme.e");
    REQUIRE(dependency.required);
    REQUIRE(dependency.state == PluginState::Running);
    REQUIRE(transitive.required);
    REQUIRE(transitive.state == PluginState::Running);
    REQUIRE(record(*manager, "com.acme.r").state == PluginState::Running);
    REQUIRE(record(*manager, "com.acme.r").requiredBy.empty());
    REQUIRE(record(*manager, "com.acme.e").requiredBy ==
            std::vector{PluginId{"com.acme.r"}});
    REQUIRE_FALSE(record(*manager, "com.acme.e").enabled);
    REQUIRE_FALSE(record(*manager, "com.acme.f").required);
}

TEST_CASE_METHOD(DependenciesFixture,
                 "A Required Plugin whose dependency can't run is reported as "
                 "required",
                 "[Plugins][Dependencies]")
{
    rules.required = {PluginId{"com.acme.r"}};
    loader.addPluginWithFields("/plugins", "com.acme.r",
                               dependingOn({needs("com.acme.d")}));
    loader.addPlugin("/plugins", "com.acme.d", failingToStart());
    const auto manager = createManager();

    const auto notRunning = manager->startPlugins();

    REQUIRE(idsOf(notRunning) ==
            std::vector<QString>{"com.acme.d", "com.acme.r"});
    REQUIRE(record(*manager, "com.acme.r").reason ==
            "Needs Name of com.acme.d, which failed");
    REQUIRE(
        logger->hasErrorMentioning("The required plugin com.acme.r doesn't "
                                   "run: Needs com.acme.d, which failed"));
    REQUIRE(
        logger->hasErrorMentioning("The required plugin com.acme.d isn't "
                                   "running: it failed"));
    REQUIRE(idsOf(manager->unexpectedlyNotRunning()) ==
            std::vector<QString>{"com.acme.r"});
}

TEST_CASE_METHOD(DependenciesFixture,
                 "A missing Required Plugin is reported as not running",
                 "[Plugins][Dependencies]")
{
    rules.required     = {PluginId{"com.acme.r"}};
    const auto manager = createManager();

    REQUIRE(manager->startPlugins().size() == 1);

    REQUIRE(idsOf(manager->unexpectedlyNotRunning()) ==
            std::vector<QString>{"com.acme.r"});
}

TEST_CASE_METHOD(DependenciesFixture,
                 "The Close Checks of a dependent run before those of its "
                 "dependency",
                 "[Plugins][Dependencies]")
{
    std::vector<std::string> asked;
    // A const char* capture keeps the lambdas trivially copyable: a
    // std::string one trips bugprone-exception-escape (macOS clang-tidy 21).
    const auto registering = [&asked](const char* name) {
        InMemoryPlugin plugin;
        plugin.onStart = [&asked, name](PluginContext& given) {
            given.closeChecks().registerCloseCheck([&asked, name] {
                asked.emplace_back(name);
                return CloseCheckAnswer::GoOn;
            });
            return PluginStartResult::success();
        };
        return plugin;
    };
    loader.addPluginWithFields("/plugins", "com.acme.a",
                               dependingOn({needs("com.acme.b")}),
                               registering("dependent"));
    loader.addPlugin("/plugins", "com.acme.b", registering("dependency"));
    const auto manager = createManager();
    static_cast<void>(manager->startPlugins());

    REQUIRE(closeChecks.runCloseChecks());

    REQUIRE(asked == std::vector<std::string>{"dependent", "dependency"});
}
