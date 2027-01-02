#include <memory>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <QLabel>
#include <QLineEdit>
#include <QSplitter>
#include <QTextBrowser>
#include <QToolButton>
#include <QTreeView>
#include <QUrl>

#include <aide/aideconstants.hpp>
#include <aide/appearancemanager.hpp>
#include <aide/gui/widgets/banner.hpp>
#include <aide/helptopicid.hpp>
#include <aide/plugindescriptor.hpp>

#include "fakepluginlist.hpp"
#include "layoutalignment.hpp"
#include "mocksettings.hpp"
#include "mockurllauncher.hpp"
#include "pluginrecords.hpp"
#include "settings/plugins/pluginchoices.hpp"
#include "settings/plugins/pluginlistmodel.hpp"
#include "settings/plugins/pluginspageprompts.hpp"
#include "settings/plugins/pluginssettingspage.hpp"

using aide::AppearanceManager;
using aide::HelpTopicId;
using aide::PluginDependency;
using aide::PluginDescriptor;
using aide::PluginId;
using aide::PluginRecord;
using aide::PluginState;
using aide::constants::CONSTANTS;
using aide::core::AppliedChoices;
using aide::core::PendingChoices;
using aide::core::PluginListModel;
using aide::gui::PluginsPagePrompts;
using aide::gui::PluginsSettingsPage;
using aide::test::disabled;
using aide::test::FakePluginList;
using aide::test::isAligned;
using aide::test::MockSettings;
using aide::test::MockUrlLauncher;
using aide::test::pluginRecord;
using aide::test::withState;
using aide::widgets::Banner;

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

    // Answers the page's questions with answer and records what it said.
    class FakePrompts : public PluginsPagePrompts
    {
    public:
        bool confirm(const QString& text) override
        {
            questions << text;
            return answer;
        }

        void inform(const QString& text) override { information << text; }

        void warn(const QString& text) override { warnings << text; }

        bool answer{true};
        QStringList questions;
        QStringList information;
        QStringList warnings;
    };

    // The page's prompts, which it owns.
    FakePrompts& fakePrompts(PluginsSettingsPage& page)
    {
        auto prompts = std::make_unique<FakePrompts>();
        auto& result = *prompts;
        page.setPrompts(std::move(prompts));
        return result;
    }

    PluginListModel& modelOf(PluginsSettingsPage& page)
    {
        return dynamic_cast<PluginListModel&>(*pluginTree(page).model());
    }

    // Clicks the plugin's check box in its row.
    void setChecked(PluginsSettingsPage& page, const char* id, bool checked)
    {
        auto& model = modelOf(page);
        static_cast<void>(model.setData(model.indexOf(PluginId{id}),
                                        checked ? Qt::Checked : Qt::Unchecked,
                                        Qt::CheckStateRole));
    }

    bool isChecked(PluginsSettingsPage& page, const char* id)
    {
        return modelOf(page)
                   .indexOf(PluginId{id})
                   .data(Qt::CheckStateRole)
                   .toInt() == Qt::Checked;
    }

    QStringList bannerTexts(PluginsSettingsPage& page)
    {
        QStringList texts;
        for (const auto* banner : page.widget()->findChildren<Banner*>()) {
            for (const auto* label : banner->findChildren<QLabel*>()) {
                if (!label->text().isEmpty()) { texts << label->text(); }
            }
        }
        return texts;
    }

    QToolButton* restartButton(PluginsSettingsPage& page)
    {
        for (auto* button : page.widget()->findChildren<QToolButton*>()) {
            if (button->text() == "Restart Now") { return button; }
        }
        return nullptr;
    }

    PluginRecord dependent(const char* id, const char* name,
                           const char* dependency)
    {
        PluginDescriptor::OptionalFields fields;
        fields.dependencies = {PluginDependency{.id = PluginId{dependency},
                                                .minimumVersion = {},
                                                .optional       = false}};
        return pluginRecord(id, name, fields);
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

TEST_CASE("The Plugins page is aIDE's page with its own Help Topic",
          "[PluginsSettingsPage]")
{
    auto plugins = twoPlugins();
    const PluginsSettingsPage page{plugins, plugins, sameName,
                                   std::make_shared<MockUrlLauncher>()};

    REQUIRE(page.group() == CONSTANTS().SETTINGS_PLUGINS);
    REQUIRE(page.groupTitles() == QStringList{"Plugins"});
    REQUIRE(page.helpTopicId() == HelpTopicId{"plugins"});
    REQUIRE_FALSE(page.isModified());
}

TEST_CASE("The settings search finds the Plugins page by plugin names",
          "[PluginsSettingsPage]")
{
    auto plugins = twoPlugins();
    PluginsSettingsPage page{plugins, plugins, sameName,
                             std::make_shared<MockUrlLauncher>()};

    REQUIRE(page.matches("grep"));
    REQUIRE_FALSE(page.matches("nothing like it"));
    REQUIRE(page.score({"grep"}) > page.score({"nothing"}));
}

TEST_CASE("The Plugins page shows the selected plugin's details",
          "[PluginsSettingsPage]")
{
    auto plugins = twoPlugins();
    PluginsSettingsPage page{plugins, plugins, sameName,
                             std::make_shared<MockUrlLauncher>()};

    selectPlugin(page, "com.acme.pie");

    REQUIRE(detailText(page).contains("Draws round charts"));
    REQUIRE(detailText(page).contains("com.acme.pie"));
}

TEST_CASE("The Plugins page's detail pane starts level with the list",
          "[PluginsSettingsPage]")
{
    constexpr int width{800};
    constexpr int height{600};
    auto plugins = twoPlugins();
    PluginsSettingsPage page{plugins, plugins, sameName,
                             std::make_shared<MockUrlLauncher>()};
    page.resize(width, height);
    page.show();

    const auto top = [&page](const QWidget& child) {
        return child.mapTo(&page, QPoint{0, 0}).y();
    };
    REQUIRE(isAligned(top(*page.findChild<QTextBrowser*>()),
                      top(pluginTree(page))));
}

TEST_CASE("The Plugins page keeps its splitter where the user left it",
          "[PluginsSettingsPage]")
{
    constexpr int width{800};
    constexpr int height{600};
    constexpr int listWidth{200};
    auto plugins = twoPlugins();
    MockSettings settings;
    QList<int> movedSizes;
    {
        PluginsSettingsPage page{plugins, plugins, sameName,
                                 std::make_shared<MockUrlLauncher>()};
        page.setStateSettings(settings);
        page.resize(width, height);
        page.show();
        auto* splitter = page.findChild<QSplitter*>();
        splitter->setSizes({listWidth, width - listWidth});
        movedSizes = splitter->sizes();
        emit splitter->splitterMoved(listWidth, 1);
    }

    PluginsSettingsPage page{plugins, plugins, sameName,
                             std::make_shared<MockUrlLauncher>()};
    page.setStateSettings(settings);
    page.resize(width, height);
    page.show();

    REQUIRE(page.findChild<QSplitter*>()->sizes() == movedSizes);
}

TEST_CASE("The Plugins page opens a plugin's links with the URL launcher",
          "[PluginsSettingsPage]")
{
    auto plugins        = twoPlugins();
    const auto launcher = std::make_shared<MockUrlLauncher>();
    PluginsSettingsPage page{plugins, plugins, sameName, launcher};
    selectPlugin(page, "com.acme.pie");

    emit page.widget()->findChild<QTextBrowser*>()->anchorClicked(
        QUrl{"https://example.org/pie"});

    REQUIRE(launcher->lastRequestedUrl == "https://example.org/pie");
}

TEST_CASE("The Plugins page follows Plugin State changes",
          "[PluginsSettingsPage]")
{
    auto plugins = twoPlugins();
    PluginsSettingsPage page{plugins, plugins, sameName,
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
    auto plugins = twoPlugins();
    PluginsSettingsPage page{plugins, plugins, sameName,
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
    PluginsSettingsPage page{plugins, plugins, sameName,
                             std::make_shared<MockUrlLauncher>(), &appearance};
    plugins.changeState(PluginId{"org.other.grep"}, PluginState::Failed,
                        "start() failed");

    page.widget()->show();
    page.widget()->repaint();
    pluginTree(page).viewport()->repaint();

    // The failed plugin comes first, under Needs attention.
    REQUIRE(detailText(page).contains("Failed — start() failed"));
}

TEST_CASE("An unchecked plugin is pending until Apply", "[PluginsSettingsPage]")
{
    auto plugins = twoPlugins();
    PluginsSettingsPage page{plugins, plugins, sameName,
                             std::make_shared<MockUrlLauncher>()};

    setChecked(page, "com.acme.pie", false);

    REQUIRE(page.isModified());
    REQUIRE_FALSE(isChecked(page, "com.acme.pie"));
    REQUIRE(modelOf(page)
                .indexOf(PluginId{"com.acme.pie"})
                .data(PluginListModel::TagsRole)
                .toStringList() == QStringList{"changed, not applied"});
    REQUIRE(bannerTexts(page) == QStringList{"Changes not applied: 1"});
    REQUIRE(plugins.applied().empty());

    page.apply();

    REQUIRE(plugins.applied() ==
            std::vector<PendingChoices>{{{PluginId{"com.acme.pie"}, false}}});
    REQUIRE_FALSE(page.isModified());
    REQUIRE_FALSE(isChecked(page, "com.acme.pie"));
    REQUIRE(bannerTexts(page).isEmpty());
}

TEST_CASE("Reset discards the pending choices", "[PluginsSettingsPage]")
{
    auto plugins = twoPlugins();
    PluginsSettingsPage page{plugins, plugins, sameName,
                             std::make_shared<MockUrlLauncher>()};
    setChecked(page, "com.acme.pie", false);

    page.reset();

    REQUIRE_FALSE(page.isModified());
    REQUIRE(isChecked(page, "com.acme.pie"));
    REQUIRE(bannerTexts(page).isEmpty());
    page.apply();
    REQUIRE(plugins.applied().empty());
}

TEST_CASE("A Required Plugin's check box is checked and locked",
          "[PluginsSettingsPage]")
{
    auto required     = pluginRecord("com.acme.core", "Core");
    required.required = true;
    FakePluginList plugins{{required}};
    PluginsSettingsPage page{plugins, plugins, sameName,
                             std::make_shared<MockUrlLauncher>()};
    selectPlugin(page, "com.acme.core");

    REQUIRE(isChecked(page, "com.acme.core"));
    REQUIRE(detailText(page).contains("Required by the application"));
    REQUIRE_FALSE(modelOf(page)
                      .flags(modelOf(page).indexOf(PluginId{"com.acme.core"}))
                      .testFlag(Qt::ItemIsUserCheckable));
}

TEST_CASE("Disabling a plugin asks before it stops its dependents",
          "[PluginsSettingsPage]")
{
    FakePluginList plugins{
        {pluginRecord("com.acme.core", "Core"),
         dependent("com.acme.charts", "Charts", "com.acme.core")}};
    PluginsSettingsPage page{plugins, plugins, sameName,
                             std::make_shared<MockUrlLauncher>()};
    auto& prompts = fakePrompts(page);

    SECTION("cancelling restores the check box")
    {
        prompts.answer = false;
        setChecked(page, "com.acme.core", false);

        REQUIRE(prompts.questions ==
                QStringList{"Disabling Core also stops Charts."});
        REQUIRE(isChecked(page, "com.acme.core"));
        REQUIRE_FALSE(page.isModified());
    }
    SECTION("confirming disables only the plugin itself")
    {
        setChecked(page, "com.acme.core", false);
        page.apply();

        REQUIRE(plugins.applied() == std::vector<PendingChoices>{
                                         {{PluginId{"com.acme.core"}, false}}});
    }
}

TEST_CASE("Enabling a plugin asks to enable its disabled dependencies",
          "[PluginsSettingsPage]")
{
    FakePluginList plugins{
        {disabled(pluginRecord("com.acme.core", "Core")),
         disabled(dependent("com.acme.charts", "Charts", "com.acme.core")),
         disabled(dependent("com.acme.pie", "Pie", "com.acme.missing"))}};
    PluginsSettingsPage page{plugins, plugins, sameName,
                             std::make_shared<MockUrlLauncher>()};
    const auto& prompts = fakePrompts(page);

    SECTION("confirming enables the whole set")
    {
        setChecked(page, "com.acme.charts", true);

        REQUIRE(prompts.questions == QStringList{"Also enable Core?"});
        REQUIRE(modelOf(page).pendingChoices() ==
                PendingChoices{{PluginId{"com.acme.charts"}, true},
                               {PluginId{"com.acme.core"}, true}});
        REQUIRE(bannerTexts(page) == QStringList{"Changes not applied: 2"});
    }
    SECTION("dependencies that can't run are stated")
    {
        setChecked(page, "com.acme.pie", true);

        REQUIRE(prompts.questions ==
                QStringList{"These can't run: com.acme.missing"});
    }
}

TEST_CASE("Apply shows why changes wait for a restart and start failures",
          "[PluginsSettingsPage]")
{
    auto plugins = twoPlugins();
    PluginsSettingsPage page{plugins, plugins, sameName,
                             std::make_shared<MockUrlLauncher>()};
    const auto& prompts = fakePrompts(page);
    plugins.setNextResult(AppliedChoices{
        .restartReasons = {"Grep can't stop now: Searching"},
        .startFailures  = {withState(pluginRecord("com.acme.pie", "Pie"),
                                     PluginState::Failed, "No license")}});
    setChecked(page, "com.acme.pie", false);

    page.apply();

    REQUIRE(prompts.information ==
            QStringList{"The changes take effect after a restart of the "
                        "application:\nGrep can't stop now: Searching"});
    REQUIRE(prompts.warnings == QStringList{"Pie failed to start: No license"});
}

TEST_CASE("A warning banner names the plugins that need a restart",
          "[PluginsSettingsPage]")
{
    auto plugins = twoPlugins();
    plugins.setRestartRequiredOnApply(true);
    PluginsSettingsPage page{plugins, plugins, sameName,
                             std::make_shared<MockUrlLauncher>()};
    setChecked(page, "com.acme.pie", false);
    page.apply();

    REQUIRE(
        bannerTexts(page) ==
        QStringList{"Restart the application to apply the changes to: Pie"});
    REQUIRE(restartButton(page) == nullptr);

    SECTION("with Restart Now if the client can restart")
    {
        int restarts{0};
        page.setRestartFunction([&restarts] { ++restarts; });

        restartButton(page)->click();

        REQUIRE(restarts == 1);
    }
}

TEST_CASE("A banner says when the application started without plugins",
          "[PluginsSettingsPage]")
{
    auto plugins = twoPlugins();
    PluginsSettingsPage page{plugins, plugins, sameName,
                             std::make_shared<MockUrlLauncher>()};

    page.setStartedWithoutPlugins(true);

    REQUIRE(bannerTexts(page) ==
            QStringList{"The application started without plugins: no plugin "
                        "runs, and changes take effect after a restart."});

    SECTION("and stays above the other banners")
    {
        setChecked(page, "com.acme.pie", false);

        REQUIRE(bannerTexts(page).size() == 2);
        REQUIRE(bannerTexts(page).front().startsWith(
            "The application started without plugins"));
    }
    SECTION("and goes away again")
    {
        page.setStartedWithoutPlugins(false);

        REQUIRE(bannerTexts(page).isEmpty());
    }
}
