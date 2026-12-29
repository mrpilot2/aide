#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <aide/closecheckregistryinterface.hpp>
#include <aide/plugincontext.hpp>

#include "inmemorypluginloader.hpp"
#include "plugincontextfixture.hpp"

using aide::CloseCheck;
using aide::CloseCheckAnswer;
using aide::CloseCheckHandle;
using aide::PluginContext;
using aide::PluginStartResult;
using aide::test::InMemoryPlugin;
using aide::test::PluginContextFixture;

namespace
{
    struct CloseCheckFixture : PluginContextFixture
    {
        // A Close Check that notes its name in calls.
        CloseCheck check(std::string name,
                         CloseCheckAnswer answer = CloseCheckAnswer::GoOn)
        {
            return [this, name = std::move(name), answer] {
                calls.push_back(name);
                return answer;
            };
        }

        // A plugin whose start() registers a Close Check named after it.
        InMemoryPlugin checkingPlugin(std::string name)
        {
            InMemoryPlugin plugin;
            // Not [name], which would make a const member that moving the
            // lambda copies.
            plugin.onStart = [this,
                              name = std::move(name)](PluginContext& given) {
                given.closeChecks().registerCloseCheck(check(name));
                return PluginStartResult::success();
            };
            return plugin;
        }

        std::vector<std::string> calls;
    };
} // namespace

TEST_CASE_METHOD(CloseCheckFixture,
                 "A plugin's Close Checks run in registration order before "
                 "the client's",
                 "[Plugins][PluginContext][CloseCheck]")
{
    closeChecks.registerCloseCheck(check("client first"));
    run([this](PluginContext& given) {
        given.closeChecks().registerCloseCheck(check("plugin first"));
        given.closeChecks().registerCloseCheck(check("plugin second"));
    });
    closeChecks.registerCloseCheck(check("client second"));

    REQUIRE(closeChecks.runCloseChecks());
    REQUIRE(calls == std::vector<std::string>{"plugin first", "plugin second",
                                              "client first", "client second"});
}

TEST_CASE_METHOD(CloseCheckFixture,
                 "The Close Checks of a plugin that started later run first",
                 "[Plugins][PluginContext][CloseCheck]")
{
    loader.addPlugin("/plugins", "com.acme.a", checkingPlugin("a"));
    loader.addPlugin("/plugins", "com.acme.b", checkingPlugin("b"));
    manager = createManager();
    REQUIRE(manager->startPlugins().empty());
    REQUIRE(loader.events() ==
            std::vector<std::string>{"load com.acme.a", "start com.acme.a",
                                     "load com.acme.b", "start com.acme.b"});

    REQUIRE(closeChecks.runCloseChecks());
    REQUIRE(calls == std::vector<std::string>{"b", "a"});
}

TEST_CASE_METHOD(CloseCheckFixture,
                 "A plugin's Close Check can keep the application open",
                 "[Plugins][PluginContext][CloseCheck]")
{
    closeChecks.registerCloseCheck(check("client"));
    run([this](PluginContext& given) {
        given.closeChecks().registerCloseCheck(
            check("plugin", CloseCheckAnswer::StayOpen));
    });

    REQUIRE_FALSE(closeChecks.runCloseChecks());
    REQUIRE(calls == std::vector<std::string>{"plugin"});
}

TEST_CASE_METHOD(CloseCheckFixture,
                 "A plugin's Close Checks are removed when it stops",
                 "[Plugins][PluginContext][CloseCheck]")
{
    closeChecks.registerCloseCheck(check("client"));
    run([this](PluginContext& given) {
        given.closeChecks().registerCloseCheck(check("plugin"));
    });

    manager->stopPlugins();

    REQUIRE(closeChecks.runCloseChecks());
    REQUIRE(calls == std::vector<std::string>{"client"});
}

TEST_CASE_METHOD(CloseCheckFixture,
                 "A plugin's Close Check the client unregistered is not "
                 "unregistered again when the plugin stops",
                 "[Plugins][PluginContext][CloseCheck]")
{
    run();
    const auto handle =
        context->closeChecks().registerCloseCheck(check("plugin"));
    REQUIRE(closeChecks.unregisterCloseCheck(handle));

    manager->stopPlugins();

    REQUIRE_FALSE(logger->hasWarningMentioning("Close Check"));
}

TEST_CASE_METHOD(CloseCheckFixture,
                 "The Close Checks of a plugin whose start() failed are "
                 "removed",
                 "[Plugins][PluginContext][CloseCheck]")
{
    InMemoryPlugin plugin;
    plugin.onStart = [this](PluginContext& given) {
        given.closeChecks().registerCloseCheck(check("plugin"));
        return PluginStartResult::failure("No licence");
    };
    loader.addPlugin("/plugins", "com.acme.a", std::move(plugin));
    manager = createManager();
    REQUIRE(manager->startPlugins().empty());

    REQUIRE(closeChecks.runCloseChecks());
    REQUIRE(calls.empty());
}

TEST_CASE_METHOD(CloseCheckFixture,
                 "A plugin can unregister its own Close Check",
                 "[Plugins][PluginContext][CloseCheck]")
{
    run();
    const auto handle =
        context->closeChecks().registerCloseCheck(check("plugin"));

    REQUIRE(context->closeChecks().unregisterCloseCheck(handle));

    REQUIRE(closeChecks.runCloseChecks());
    REQUIRE(calls.empty());
    REQUIRE_FALSE(logger->hasErrorMentioning("com.acme.a"));
}

TEST_CASE_METHOD(CloseCheckFixture,
                 "A plugin can't unregister the client's Close Checks",
                 "[Plugins][PluginContext][CloseCheck]")
{
    const auto clientHandle = closeChecks.registerCloseCheck(check("client"));
    run();

    REQUIRE_FALSE(context->closeChecks().unregisterCloseCheck(clientHandle));

    REQUIRE(logger->hasErrorMentioning("com.acme.a"));
    REQUIRE(closeChecks.runCloseChecks());
    REQUIRE(calls == std::vector<std::string>{"client"});
}

TEST_CASE_METHOD(CloseCheckFixture,
                 "A plugin's Close Check that throws is logged naming the "
                 "plugin and counts as go on",
                 "[Plugins][PluginContext][CloseCheck]")
{
    closeChecks.registerCloseCheck(check("client"));
    run([](PluginContext& given) {
        given.closeChecks().registerCloseCheck(
            []() -> CloseCheckAnswer { throw std::runtime_error("broken"); });
    });

    REQUIRE(closeChecks.runCloseChecks());
    REQUIRE(calls == std::vector<std::string>{"client"});
    REQUIRE(logger->hasErrorMentioning("com.acme.a"));
}

TEST_CASE_METHOD(CloseCheckFixture,
                 "A plugin can't register an empty Close Check",
                 "[Plugins][PluginContext][CloseCheck]")
{
    run();

    REQUIRE(context->closeChecks().registerCloseCheck({}) ==
            CloseCheckHandle{});
    REQUIRE(logger->hasErrorMentioning("com.acme.a"));
}
