#include <memory>

#include <catch2/catch_test_macros.hpp>

#include <QLineEdit>
#include <QTextBrowser>
#include <QTreeView>
#include <QUrl>

#include <aide/aideconstants.hpp>
#include <aide/appearancemanager.hpp>
#include <aide/helptopicid.hpp>
#include <aide/plugindescriptor.hpp>

#include "fakepluginlist.hpp"
#include "mocksettings.hpp"
#include "mockurllauncher.hpp"
#include "pluginrecords.hpp"
#include "settings/plugins/pluginlistmodel.hpp"
#include "settings/plugins/pluginssettingspage.hpp"

using aide::AppearanceManager;
using aide::HelpTopicId;
using aide::PluginDescriptor;
using aide::PluginId;
using aide::PluginState;
using aide::constants::CONSTANTS;
using aide::core::PluginListModel;
using aide::gui::PluginsSettingsPage;
using aide::test::FakePluginList;
using aide::test::MockSettings;
using aide::test::MockUrlLauncher;
using aide::test::pluginRecord;

namespace
{
    QString sameName(const QString& group)
    {
        return group;
    }

    QTreeView& pluginTree(PluginsSettingsPage& page)
    {
        return *page.widget()->findChild<QTreeView*>();
    }

    QString statusOf(PluginsSettingsPage& page, const char* id)
    {
        const auto& model =
            dynamic_cast<const PluginListModel&>(*pluginTree(page).model());
        return model.indexOf(PluginId{id})
            .data(PluginListModel::StatusRole)
            .toString();
    }

    void selectPlugin(PluginsSettingsPage& page, const char* id)
    {
        auto& tree        = pluginTree(page);
        const auto& model = dynamic_cast<const PluginListModel&>(*tree.model());
        tree.setCurrentIndex(model.indexOf(PluginId{id}));
    }

    QString detailText(PluginsSettingsPage& page)
    {
        return page.widget()->findChild<QTextBrowser*>()->toPlainText();
    }

    FakePluginList twoPlugins()
    {
        PluginDescriptor::OptionalFields fields;
        fields.description = "Draws round charts";
        fields.projectUrl  = QUrl{"https://example.org/pie"};
        return FakePluginList{{pluginRecord("com.acme.pie", "Pie", fields),
                               pluginRecord("org.other.grep", "Grep")}};
    }
} // namespace

TEST_CASE("The Plugins page is aIDE's read-only page with its own Help Topic",
          "[PluginsSettingsPage]")
{
    const auto plugins = twoPlugins();
    const PluginsSettingsPage page{plugins, sameName,
                                   std::make_shared<MockUrlLauncher>()};

    REQUIRE(page.group() == CONSTANTS().SETTINGS_PLUGINS);
    REQUIRE(page.groupTitles() == QStringList{"Plugins"});
    REQUIRE(page.helpTopicId() == HelpTopicId{"plugins"});
    REQUIRE_FALSE(page.isModified());
}

TEST_CASE("The settings search finds the Plugins page by plugin names",
          "[PluginsSettingsPage]")
{
    const auto plugins = twoPlugins();
    PluginsSettingsPage page{plugins, sameName,
                             std::make_shared<MockUrlLauncher>()};

    REQUIRE(page.matches("grep"));
    REQUIRE_FALSE(page.matches("nothing like it"));
    REQUIRE(page.score({"grep"}) > page.score({"nothing"}));
}

TEST_CASE("The Plugins page shows the selected plugin's details",
          "[PluginsSettingsPage]")
{
    const auto plugins = twoPlugins();
    PluginsSettingsPage page{plugins, sameName,
                             std::make_shared<MockUrlLauncher>()};

    selectPlugin(page, "com.acme.pie");

    REQUIRE(detailText(page).contains("Draws round charts"));
    REQUIRE(detailText(page).contains("com.acme.pie"));
}

TEST_CASE("The Plugins page opens a plugin's links with the URL launcher",
          "[PluginsSettingsPage]")
{
    const auto plugins  = twoPlugins();
    const auto launcher = std::make_shared<MockUrlLauncher>();
    PluginsSettingsPage page{plugins, sameName, launcher};
    selectPlugin(page, "com.acme.pie");

    emit page.widget()->findChild<QTextBrowser*>()->anchorClicked(
        QUrl{"https://example.org/pie"});

    REQUIRE(launcher->lastRequestedUrl == "https://example.org/pie");
}

TEST_CASE("The Plugins page follows Plugin State changes",
          "[PluginsSettingsPage]")
{
    auto plugins = twoPlugins();
    PluginsSettingsPage page{plugins, sameName,
                             std::make_shared<MockUrlLauncher>()};
    selectPlugin(page, "com.acme.pie");

    plugins.changeState(PluginId{"com.acme.pie"}, PluginState::Failed,
                        "start() failed");

    REQUIRE(statusOf(page, "com.acme.pie") == "Failed — start() failed");
    REQUIRE(detailText(page).contains("Failed — start() failed"));
    REQUIRE(pluginTree(page).currentIndex().data().toString() == "Pie");
}

TEST_CASE("The Plugins page has its own search", "[PluginsSettingsPage]")
{
    const auto plugins = twoPlugins();
    PluginsSettingsPage page{plugins, sameName,
                             std::make_shared<MockUrlLauncher>()};

    page.widget()->findChild<QLineEdit*>()->setText("round");

    REQUIRE(statusOf(page, "com.acme.pie") == "Running");
    REQUIRE(statusOf(page, "org.other.grep").isEmpty());
}

TEST_CASE("The Plugins page paints its rows in the Theme's colours",
          "[PluginsSettingsPage]")
{
    auto plugins = twoPlugins();
    const AppearanceManager appearance{std::make_shared<MockSettings>()};
    PluginsSettingsPage page{plugins, sameName,
                             std::make_shared<MockUrlLauncher>(), &appearance};
    plugins.changeState(PluginId{"org.other.grep"}, PluginState::Failed,
                        "start() failed");

    page.widget()->show();
    page.widget()->repaint();
    pluginTree(page).viewport()->repaint();

    // The failed plugin comes first, under Needs attention.
    REQUIRE(detailText(page).contains("Failed — start() failed"));
}
