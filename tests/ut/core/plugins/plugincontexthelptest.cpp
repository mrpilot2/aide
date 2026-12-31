#include <functional>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <QJsonObject>
#include <QString>
#include <QWidget>

#include <aide/helptopicid.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/plugincontext.hpp>
#include <aide/pluginid.hpp>
#include <aide/toolwindowdescriptor.hpp>

#include "inmemorypluginloader.hpp"
#include "plugincontextfixture.hpp"

using aide::HelpTopicId;
using aide::PluginContext;
using aide::PluginId;
using aide::PluginStartResult;
using aide::test::InMemoryPlugin;
using aide::test::PluginContextFixture;

using Topics = std::vector<HelpTopicId>;

namespace
{
    const PluginId PLUGIN{"com.acme.a"};

    struct HelpFixture : PluginContextFixture
    {
        // Starts com.acme.a with its own help site; start() runs @p onStart.
        void runWithHelpSite(
            const std::function<void(PluginContext&)>& onStart = {})
        {
            InMemoryPlugin plugin;
            plugin.onStart = [this, onStart](PluginContext& given) {
                context = &given;
                if (onStart) { onStart(given); }
                return PluginStartResult::success();
            };
            loader.addPluginWithFields(
                "/plugins", "com.acme.a",
                {{"helpBaseUrl", "https://help.acme.example/a"}},
                std::move(plugin));
            manager = createManager();
            REQUIRE(manager->startPlugins().empty());
        }
    };
} // namespace

TEST_CASE_METHOD(HelpFixture,
                 "A plugin without a Help Base URL declares Help Topics on "
                 "the client's help site",
                 "[Plugins][PluginContext][Help]")
{
    run();

    REQUIRE(context->declareHelpTopic(HelpTopicId{"com.acme.a/import"}));

    REQUIRE(session.help.declaredHelpTopics() ==
            Topics{HelpTopicId{"com.acme.a/import"}});
    REQUIRE(session.help.declaredHelpTopics(PLUGIN).empty());
}

TEST_CASE_METHOD(HelpFixture,
                 "A plugin with a Help Base URL declares Help Topics on its "
                 "own help site",
                 "[Plugins][PluginContext][Help]")
{
    runWithHelpSite();

    REQUIRE(context->declareHelpTopic(HelpTopicId{"com.acme.a/import"}));

    REQUIRE(session.help.declaredHelpTopics().empty());
    REQUIRE(session.help.declaredHelpTopics(PLUGIN) ==
            Topics{HelpTopicId{"com.acme.a/import"}});
}

TEST_CASE_METHOD(HelpFixture,
                 "A plugin's help site is known during its start()",
                 "[Plugins][PluginContext][Help]")
{
    bool availableInStart{false};
    runWithHelpSite([this, &availableInStart](PluginContext&) {
        availableInStart =
            session.help.isHelpAvailable(HelpTopicId{"com.acme.a/import"});
    });

    REQUIRE(availableInStart);
}

TEST_CASE_METHOD(HelpFixture,
                 "A plugin's Help Topic must start with its Plugin ID",
                 "[Plugins][PluginContext][Help]")
{
    const QString topic =
        GENERATE("keymap", "com.acme.a", "com.acme.a/", "com.acme.ab/import",
                 "com.acme.b/import", "");
    run();

    REQUIRE_FALSE(context->declareHelpTopic(HelpTopicId{topic}));

    REQUIRE(logger->hasErrorMentioning("com.acme.a"));
    REQUIRE(session.help.declaredHelpTopics().empty());
}

TEST_CASE_METHOD(HelpFixture,
                 "A plugin's Help Topics are removed when it stops",
                 "[Plugins][PluginContext][Help]")
{
    runWithHelpSite([](PluginContext& given) {
        REQUIRE(given.declareHelpTopic(HelpTopicId{"com.acme.a/import"}));
    });
    REQUIRE_FALSE(session.help.declaredHelpTopics(PLUGIN).empty());

    manager->stopPlugins();

    REQUIRE(session.help.declaredHelpTopics(PLUGIN).empty());
    REQUIRE_FALSE(
        session.help.isHelpAvailable(HelpTopicId{"com.acme.a/import"}));
}

TEST_CASE_METHOD(HelpFixture,
                 "The Help Topics of a plugin whose start() failed are "
                 "removed",
                 "[Plugins][PluginContext][Help]")
{
    InMemoryPlugin plugin;
    plugin.onStart = [](PluginContext& given) {
        given.declareHelpTopic(HelpTopicId{"com.acme.a/import"});
        return PluginStartResult::failure("No licence");
    };
    loader.addPlugin("/plugins", "com.acme.a", std::move(plugin));
    manager = createManager();
    REQUIRE(manager->startPlugins().empty());

    REQUIRE(session.help.declaredHelpTopics().empty());
}

TEST_CASE_METHOD(HelpFixture,
                 "A client Tool Window offers help on a plugin's site only "
                 "while that plugin runs",
                 "[Plugins][PluginContext][Help]")
{
    const aide::HierarchicalId charts{"client.charts"};
    // The session's config has no client Help Base URL.
    session.manager.registerToolWindow(
        aide::ToolWindowDescriptor{charts, "Charts"}.setHelpTopic(
            HelpTopicId{"com.acme.a/charts"}),
        new QWidget);
    REQUIRE_FALSE(session.view.offersHelp(charts));

    runWithHelpSite();
    REQUIRE(session.view.offersHelp(charts));

    manager->stopPlugins();
    REQUIRE_FALSE(session.view.offersHelp(charts));
}
