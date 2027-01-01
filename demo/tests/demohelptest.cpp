#include <algorithm>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <QAction>
#include <QDir>
#include <QFileInfo>
#include <QStringList>
#include <QTest>
#include <QWidget>

#include <aide/aideconstants.hpp>
#include <aide/applicationconfig.hpp>
#include <aide/builtintoolwindows.hpp>
#include <aide/helptopicid.hpp>
#include <aide/mainwindowinterface.hpp>
#include <aide/pluginid.hpp>
#include <aide/pluginlistinterface.hpp>
#include <aide/pluginrecord.hpp>
#include <aide/settings/settingspage.hpp>
#include <aide/settings/settingspageregistry.hpp>
#include <aide/toolwindowdescriptor.hpp>
#include <aide/toolwindowmanagerinterface.hpp>

#include "demoapplication.hpp"

using aide::HelpTopicId;
using aide::constants::CONSTANTS;
using demo::test::DemoApplication;

namespace
{
    // Directory of the built demo End-User Help site (mkdocs `site_dir`).
    // The coverage test is skipped when it is unset, so plain ctest runs
    // do not need mkdocs.
    constexpr const char* SITE_DIR_VARIABLE{"AIDE_DEMO_HELP_SITE_DIR"};

    // The demo's Help Base URL, the root of the site.
    constexpr const char* DEMO_HELP_URL{
        "https://mrpilot2.github.io/aide/demo-help/"};

    bool contains(const std::vector<HelpTopicId>& topics, const char* id)
    {
        return std::ranges::find(topics, HelpTopicId{id}) != topics.end();
    }

    bool hasPage(const QString& siteDir, const QString& path)
    {
        return QFileInfo(QDir(siteDir).filePath(path + "/index.html")).isFile();
    }

    // The topics of the plugins with a help site of their own, a section of
    // the demo's, that have no page where Context Help opens them.
    QStringList pluginTopicsWithoutPage(DemoApplication& demo,
                                        const QString& siteDir)
    {
        QStringList missing;
        const QString root{DEMO_HELP_URL};
        for (const auto& plugin : demo.app.plugins().plugins()) {
            for (const auto& topic :
                 demo.app.declaredHelpTopics(plugin.descriptor.id())) {
                demo.browser->lastRequestedUrl.reset();
                demo.app.showHelp(topic);
                const auto url = QString::fromStdString(
                    demo.browser->lastRequestedUrl.value_or(std::string{}));
                if (!url.startsWith(root) ||
                    !hasPage(siteDir, url.mid(root.size()))) {
                    missing << topic.value();
                }
            }
        }
        return missing;
    }

    bool toolWindowsBuilt()
    {
        return aide::ApplicationConfig::isAvailable(
            aide::ApplicationConfig::Feature::ToolWindows);
    }
} // namespace

TEST_CASE("Demo declares its own and the built-in Help Topics",
          "[Application][Help]")
{
    const DemoApplication demo;

    const auto topics = demo.app.declaredHelpTopics();

    REQUIRE_FALSE(topics.empty());
    REQUIRE(contains(topics, "demo-settings"));
    REQUIRE(contains(topics, "demo-workspace"));
    REQUIRE(contains(topics, "appearance"));
    REQUIRE(contains(topics, "keymap"));
    REQUIRE(contains(topics, "notifications"));
}

TEST_CASE("Demo gives the Project Tool Window its own Help Topic",
          "[Application][Help]")
{
    if (!toolWindowsBuilt()) {
        SKIP("aIDE is built without the Tool Windows component");
    }
    const DemoApplication demo;

    REQUIRE(contains(demo.app.declaredHelpTopics(), "demo-project"));
}

TEST_CASE("Demo shows the Notifications Tool Window on the right, hidden",
          "[Application][Help]")
{
    if (!toolWindowsBuilt()) {
        SKIP("aIDE is built without the Tool Windows component");
    }
    const DemoApplication demo;
    const auto& manager = demo.app.toolWindowManager();
    const auto& id      = aide::notificationsToolWindowId();

    REQUIRE(manager.anchor(id) == aide::ToolWindowAnchor::Right);
    REQUIRE(manager.split(id) == aide::ToolWindowSplit::Primary);
    REQUIRE_FALSE(manager.isVisible(id));
    REQUIRE(
        contains(demo.app.declaredHelpTopics(), "notifications-tool-window"));
}

TEST_CASE("Demo toggles the Notifications Tool Window with Alt+2",
          "[Application][Help]")
{
    if (!toolWindowsBuilt()) {
        SKIP("aIDE is built without the Tool Windows component");
    }
    const DemoApplication demo;

    const auto& actions = demo.app.actionRegistry()->actions();
    const auto activate =
        actions.find(CONSTANTS().WINDOW_TOOL_WINDOWS.addLevel("Notifications"));
    REQUIRE(activate != actions.end());
    REQUIRE(activate->second.defaultKeySequences ==
            QList<QKeySequence>{QKeySequence(Qt::ALT | Qt::Key_2)});
}

TEST_CASE("Demo shows the Log Tool Window at the bottom, visible",
          "[Application][Help]")
{
    if (!toolWindowsBuilt()) {
        SKIP("aIDE is built without the Tool Windows component");
    }
    const DemoApplication demo;
    const auto& manager = demo.app.toolWindowManager();
    const auto& id      = aide::logToolWindowId();

    REQUIRE(manager.anchor(id) == aide::ToolWindowAnchor::Bottom);
    REQUIRE(manager.split(id) == aide::ToolWindowSplit::Primary);
    REQUIRE(manager.isVisible(id));
    REQUIRE(contains(demo.app.declaredHelpTopics(), "log-tool-window"));
}

TEST_CASE("Demo toggles the Log Tool Window with Alt+3", "[Application][Help]")
{
    if (!toolWindowsBuilt()) {
        SKIP("aIDE is built without the Tool Windows component");
    }
    const DemoApplication demo;

    const auto& actions = demo.app.actionRegistry()->actions();
    const auto activate =
        actions.find(CONSTANTS().WINDOW_TOOL_WINDOWS.addLevel("Log"));
    REQUIRE(activate != actions.end());
    REQUIRE(activate->second.defaultKeySequences ==
            QList<QKeySequence>{QKeySequence(Qt::ALT | Qt::Key_3)});
}

TEST_CASE("Every demo Help Topic has a page in the demo help site",
          "[Application][Help]")
{
    const auto siteDir = qEnvironmentVariable(SITE_DIR_VARIABLE);
    if (siteDir.isEmpty()) {
        SKIP(SITE_DIR_VARIABLE
             << " is not set; build the demo help site and point it at the "
                "site directory to run this check");
    }

    DemoApplication demo;
    const auto topics = demo.app.declaredHelpTopics();
    REQUIRE_FALSE(topics.empty());

    QStringList missing;
    for (const auto& topic : topics) {
        if (!hasPage(siteDir, topic.value())) { missing << topic.value(); }
    }
    missing << pluginTopicsWithoutPage(demo, siteDir);

    INFO("site directory: " << siteDir.toStdString());
    INFO("Help Topics without a page: " << missing.join(", ").toStdString());
    REQUIRE(missing.isEmpty());
}

#ifdef AIDE_DEMO_PLUGINS
TEST_CASE("Demo runs the Sample plugin with its help on the demo help site",
          "[Application][Help]")
{
    const DemoApplication demo;
    const aide::PluginId sampleId{"org.aide.demo.sample"};

    const auto sample = demo.app.plugins().plugin(sampleId);
    REQUIRE(sample.has_value());
    // NOLINTNEXTLINE(bugprone-unchecked-optional-access)
    REQUIRE(sample->state == aide::PluginState::Running);
    REQUIRE_FALSE(demo.app.declaredHelpTopics(sampleId).empty());
}

// The Sample Companion has no helpBaseUrl: its topics are among the demo's
// own, whose pages the coverage test above checks.
TEST_CASE("Demo opens the Sample Companion's help on the demo help site",
          "[Application][Help]")
{
    DemoApplication demo;
    const aide::PluginId companionId{"org.aide.demo.sample-companion"};

    const auto topics = demo.app.declaredHelpTopics();
    REQUIRE(contains(topics, "org.aide.demo.sample-companion/overview"));
    REQUIRE(contains(topics, "org.aide.demo.sample-companion/settings"));
    REQUIRE(demo.app.declaredHelpTopics(companionId).empty());

    REQUIRE(demo.app.showHelp(
        HelpTopicId{"org.aide.demo.sample-companion/overview"}));
    REQUIRE(demo.browser->lastRequestedUrl ==
            std::string("https://mrpilot2.github.io/aide/demo-help/"
                        "org.aide.demo.sample-companion/overview/"));
}
#endif

TEST_CASE("Demo Help Contents opens the root of the demo-help site",
          "[Application][Help]")
{
    const DemoApplication demo;

    const auto action =
        demo.app.actionRegistry()->action(CONSTANTS().HELP_CONTENTS);
    REQUIRE(action.has_value());

    // NOLINTNEXTLINE(bugprone-unchecked-optional-access)
    action.value()->trigger();

    REQUIRE(demo.browser->lastRequestedUrl ==
            std::string("https://mrpilot2.github.io/aide/demo-help/"));
}

// The settings dialog's Help button opens the selected page's helpTopicId()
// (covered by aIDE's own tests), so the demo only has to give its pages a
// topic that help can open.
TEST_CASE("Demo settings pages open the demo-settings Help Page",
          "[Application][Help]")
{
    DemoApplication demo;

    // Both "Demo Subpage 1.x" pages; the other pages are aIDE's own.
    constexpr auto demoPageCount{2};
    const auto& pages = demo.app.settingsPageRegistry().settingsPages();
    REQUIRE(std::ranges::count_if(pages, [](const auto& page) {
                return page->helpTopicId() == HelpTopicId{"demo-settings"};
            }) == demoPageCount);

    REQUIRE(demo.app.showHelp(HelpTopicId{"demo-settings"}));
    REQUIRE(demo.browser->lastRequestedUrl ==
            std::string(
                "https://mrpilot2.github.io/aide/demo-help/demo-settings/"));
}

TEST_CASE("Demo Context Help in the workspace opens the demo-workspace page",
          "[Application][Help]")
{
    const DemoApplication demo;

    auto* mainWindow = demo.app.mainWindow().get();
    mainWindow->show();
    mainWindow->activateWindow();
    REQUIRE(QTest::qWaitForWindowActive(mainWindow));

    // The central widget carries the topic, with or without Tool Windows.
    mainWindow->centralWidget()->setFocus();

    QTest::keySequence(mainWindow, QKeySequence(QKeySequence::HelpContents));

    REQUIRE(demo.browser->lastRequestedUrl ==
            std::string(
                "https://mrpilot2.github.io/aide/demo-help/demo-workspace/"));
}
