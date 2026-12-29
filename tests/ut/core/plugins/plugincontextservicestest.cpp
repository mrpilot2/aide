#include <thread>

#include <catch2/catch_test_macros.hpp>

#include <QJsonArray>
#include <QJsonObject>

#include <aide/plugincontext.hpp>
#include <aide/serviceid.hpp>
#include <aide/servicesinterface.hpp>

#include "inmemorypluginloader.hpp"
#include "plugincontextfixture.hpp"

using aide::PluginContext;
using aide::PluginStartResult;
using aide::ServiceId;
using aide::test::InMemoryPlugin;
using aide::test::PluginContextFixture;

namespace
{
    class Greeter
    {
    public:
        static constexpr ServiceId serviceId{"com.example.greeter", 1};

        virtual ~Greeter() = default;
    };

    // The next version of Greeter.
    class GreeterV2
    {
    public:
        static constexpr ServiceId serviceId{"com.example.greeter", 2};

        virtual ~GreeterV2() = default;
    };

    // A Service of the plugin com.acme.a.
    class Counter
    {
    public:
        static constexpr ServiceId serviceId{"com.acme.a.counter", 1};

        virtual ~Counter() = default;
    };

    class Impostor
    {
    public:
        static constexpr ServiceId serviceId{"com.acme.ab.counter", 1};

        virtual ~Impostor() = default;
    };

    class Reserved
    {
    public:
        static constexpr ServiceId serviceId{"aide.settings", 1};

        virtual ~Reserved() = default;
    };

    struct ServicesFixture : PluginContextFixture
    {
        // com.acme.a, which publishes counter in start().
        void addPublisher(bool startSucceeds = true)
        {
            InMemoryPlugin plugin;
            plugin.onStart = [this, startSucceeds](PluginContext& given) {
                given.services().publish<Counter>(counter);
                return startSucceeds ? PluginStartResult::success()
                                     : PluginStartResult::failure("Broken");
            };
            loader.addPlugin("/plugins", "com.acme.a", std::move(plugin));
        }

        // com.acme.b, which depends on com.acme.a and notes in found what it
        // finds of it.
        void addFinder()
        {
            InMemoryPlugin plugin;
            plugin.onStart = [this](PluginContext& given) {
                found = given.services().find<Counter>();
                return PluginStartResult::success();
            };
            loader.addPluginWithFields(
                "/plugins", "com.acme.b",
                {{"dependencies",
                  QJsonArray{QJsonObject{{"id", "com.acme.a"}}}}},
                std::move(plugin));
        }

        // Used by the tests, which cppcheck doesn't see.
        // cppcheck-suppress unusedStructMember
        Greeter greeter;
        // cppcheck-suppress unusedStructMember
        GreeterV2 greeterV2;
        Counter counter;
        Counter* found{nullptr};
    };
} // namespace

TEST_CASE_METHOD(ServicesFixture,
                 "A plugin finds the Services the client published",
                 "[Plugins][PluginContext][Services]")
{
    REQUIRE(services.publish<Greeter>(greeter));
    Greeter* inStart{nullptr};

    run([&inStart](PluginContext& given) {
        inStart = given.services().find<Greeter>();
    });

    REQUIRE(inStart == &greeter);
}

TEST_CASE_METHOD(ServicesFixture,
                 "A Service that isn't published isn't found, which is logged",
                 "[Plugins][PluginContext][Services]")
{
    run();

    REQUIRE(context->services().find<Greeter>() == nullptr);

    REQUIRE(logger->hasWarningMentioning("com.example.greeter"));
    REQUIRE(logger->hasWarningMentioning("none is published"));
}

TEST_CASE_METHOD(ServicesFixture,
                 "A Service of another version isn't found, which logs both "
                 "versions",
                 "[Plugins][PluginContext][Services]")
{
    REQUIRE(services.publish<Greeter>(greeter));
    run();

    REQUIRE(context->services().find<GreeterV2>() == nullptr);

    REQUIRE(logger->hasWarningMentioning(
        "found no Service com.example.greeter version 2: only version 1 is "
        "published"));
}

TEST_CASE_METHOD(ServicesFixture,
                 "Several versions of a Service can be published side by side",
                 "[Plugins][PluginContext][Services]")
{
    REQUIRE(services.publish<Greeter>(greeter));
    REQUIRE(services.publish<GreeterV2>(greeterV2));
    run();

    REQUIRE(context->services().find<Greeter>() == &greeter);
    REQUIRE(context->services().find<GreeterV2>() == &greeterV2);
}

TEST_CASE_METHOD(ServicesFixture, "A Service ID and version has one provider",
                 "[Plugins][PluginContext][Services]")
{
    Greeter other;
    REQUIRE(services.publish<Greeter>(greeter));

    REQUIRE_FALSE(services.publish<Greeter>(other));

    REQUIRE(logger->hasErrorMentioning("already published"));
    run();
    REQUIRE(context->services().find<Greeter>() == &greeter);
}

TEST_CASE_METHOD(ServicesFixture,
                 "The client can't publish Services with the prefix aide.",
                 "[Plugins][Services]")
{
    Reserved reserved;

    REQUIRE_FALSE(services.publish<Reserved>(reserved));

    REQUIRE(logger->hasErrorMentioning("aide.settings"));
}

TEST_CASE_METHOD(ServicesFixture,
                 "The client publishes Services on the GUI thread only",
                 "[Plugins][Services]")
{
    bool published{true};

    std::thread{[&] {
        published = services.publish<Greeter>(greeter);
    }}.join();

    REQUIRE_FALSE(published);
    REQUIRE(logger->hasErrorMentioning("GUI thread"));
}

TEST_CASE_METHOD(ServicesFixture,
                 "No Service is published after the plugins started",
                 "[Plugins][Services]")
{
    services.closeClientPublishing();

    REQUIRE_FALSE(services.publish<Greeter>(greeter));

    REQUIRE(logger->hasErrorMentioning("startPlugins()"));
}

TEST_CASE_METHOD(ServicesFixture,
                 "A plugin finds the Services another plugin published in "
                 "its start()",
                 "[Plugins][PluginContext][Services]")
{
    addPublisher();
    addFinder();
    manager = createManager();

    REQUIRE(manager->startPlugins().empty());

    REQUIRE(found == &counter);
}

TEST_CASE_METHOD(ServicesFixture,
                 "A plugin publishes Services only during its start()",
                 "[Plugins][PluginContext][Services]")
{
    run();

    REQUIRE_FALSE(context->services().publish<Counter>(counter));

    REQUIRE(logger->hasErrorMentioning("com.acme.a"));
    REQUIRE_FALSE(services.isPublished(Counter::serviceId));
}

TEST_CASE_METHOD(ServicesFixture,
                 "The IDs of a plugin's Services start with its Plugin ID",
                 "[Plugins][PluginContext][Services]")
{
    Impostor impostor;
    bool published{true};

    run([&](PluginContext& given) {
        published = given.services().publish<Impostor>(impostor);
    });

    REQUIRE_FALSE(published);
    REQUIRE(logger->hasErrorMentioning("com.acme.ab.counter"));
}

TEST_CASE_METHOD(ServicesFixture,
                 "A plugin's Services are withdrawn after its stop(), before "
                 "its object is destroyed",
                 "[Plugins][PluginContext][Services]")
{
    bool publishedInStop{false};
    bool publishedInDestructor{true};
    InMemoryPlugin plugin;
    plugin.onStop = [&] {
        publishedInStop = services.isPublished(Counter::serviceId);
    };
    plugin.onDestroy = [&] {
        publishedInDestructor = services.isPublished(Counter::serviceId);
    };
    run(
        [this](PluginContext& given) {
            given.services().publish<Counter>(counter);
        },
        std::move(plugin));

    manager->stopPlugins();

    REQUIRE(publishedInStop);
    REQUIRE_FALSE(publishedInDestructor);
}

TEST_CASE_METHOD(ServicesFixture,
                 "The Services of a plugin whose start() failed are withdrawn",
                 "[Plugins][PluginContext][Services]")
{
    addPublisher(false);
    addFinder();
    manager = createManager();

    REQUIRE(manager->startPlugins().empty());

    REQUIRE(found == nullptr);
    REQUIRE_FALSE(services.isPublished(Counter::serviceId));
}

TEST_CASE_METHOD(ServicesFixture, "A stopped plugin finds no Services",
                 "[Plugins][PluginContext][Services]")
{
    REQUIRE(services.publish<Greeter>(greeter));
    Greeter* afterStop{&greeter};
    InMemoryPlugin plugin;
    plugin.onDestroy = [&] {
        afterStop = context->services().find<Greeter>();
    };
    run({}, std::move(plugin));

    manager->stopPlugins();

    REQUIRE(afterStop == nullptr);
    REQUIRE(logger->hasErrorMentioning(
        "found no Service com.example.greeter version 1"));
}

TEST_CASE_METHOD(ServicesFixture,
                 "A plugin finds and publishes Services on the GUI thread only",
                 "[Plugins][PluginContext][Services]")
{
    REQUIRE(services.publish<Greeter>(greeter));
    Greeter* foundInThread{&greeter};
    bool published{true};
    run([&](PluginContext& given) {
        std::thread{[&] {
            foundInThread = given.services().find<Greeter>();
            published     = given.services().publish<Counter>(counter);
        }}.join();
    });

    REQUIRE(foundInThread == nullptr);
    REQUIRE_FALSE(published);
    REQUIRE(logger->hasErrorMentioning(
        "found no Service com.example.greeter version 1: it can use its "
        "Plugin Context only on the GUI thread"));
    REQUIRE(logger->hasErrorMentioning(
        "can't publish Service com.acme.a.counter version 1"));
}
