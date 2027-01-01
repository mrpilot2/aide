// The Sample plugin started by the Plugin Test Host, against a stand-in for
// the demo's workspace: what a plugin author tests before shipping.
#include <algorithm>
#include <memory>
#include <optional>
#include <tuple>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <QAction>
#include <QLocale>
#include <QString>
#include <QStringList>

#include <AideDemoPluginSdk/pluginsdkinfo.hpp>
#include <aide/actionregistryinterface.hpp>
#include <aide/application.hpp>
#include <aide/applicationconfig.hpp>
#include <aide/helptopicid.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/notificationmanagerinterface.hpp>
#include <aide/pluginid.hpp>
#include <aide/pluginrecord.hpp>
#include <aide/plugintesthost.hpp>
#include <aide/registration.hpp>
#include <aide/servicepublisherinterface.hpp>
#include <aide/settings/settingspage.hpp>
#include <aide/settings/settingspageregistry.hpp>
#include <aide/toolwindowmanagerinterface.hpp>
#include <demo/workspaceservice.hpp>

using aide::HelpTopicId;
using aide::HierarchicalId;
using aide::PluginId;
using aide::PluginState;
using aide::PluginTestHost;
using aide::Registration;

namespace
{
    const PluginId& sampleId()
    {
        static const PluginId id{"org.aide.demo.sample"};
        return id;
    }

    // What the demo's workspace would show.
    class StandInWorkspace : public demo::WorkspaceService
    {
    public:
        void showMessage(const QString& text) override { messages << text; }

        Registration registerProjectItem(const QString& name) override
        {
            projectItems << name;
            return Registration{[this, name] {
                projectItems.removeOne(name);
            }};
        }

        QStringList messages;
        QStringList projectItems;
    };

    // Sets the language of the applications created while it exists. Not
    // aIDE's test support, which a plugin built out of tree doesn't have.
    class LanguageGuard
    {
    public:
        explicit LanguageGuard(const QLocale& locale)
        {
            QLocale::setDefault(locale);
        }
        ~LanguageGuard() { QLocale::setDefault(m_before); }

        LanguageGuard(const LanguageGuard&)            = delete;
        LanguageGuard& operator=(const LanguageGuard&) = delete;
        LanguageGuard(LanguageGuard&&)                 = delete;
        LanguageGuard& operator=(LanguageGuard&&)      = delete;

    private:
        QLocale m_before;
    };

    struct Options
    {
        bool publishWorkspace{true};
        bool toolWindows{false};
        QLocale language{QLocale::English, QLocale::UnitedStates};
    };

    // The Sample plugin running against the stand-in, in English unless
    // told otherwise.
    struct SampleHost
    {
        explicit SampleHost(const Options& options = {})
            : language{options.language}
            , host{std::make_unique<PluginTestHost>(aide::pluginsUnderTest(),
                                                    aidedemo::pluginSdkInfo(),
                                                    config(options))}
        {
            const bool publishWorkspace = options.publishWorkspace;
            if (publishWorkspace) {
                host->services().publish<demo::WorkspaceService>(workspace);
            }
            std::ignore = host->startPlugins();
        }

        [[nodiscard]] QAction* action(const char* name) const
        {
            const auto found = host->application().actionRegistry()->action(
                HierarchicalId("org.aide.demo.sample")(name));
            return found.value_or(nullptr);
        }

        LanguageGuard language;
        // Outlives the host, which stops the plugin.
        StandInWorkspace workspace;
        std::unique_ptr<PluginTestHost> host;

    private:
        static aide::ApplicationConfig config(const Options& options)
        {
            aide::Application::disableLoggingToConsole();
            aide::ApplicationConfig config;
            config.setEnabled(aide::ApplicationConfig::Feature::ToolWindows,
                              options.toolWindows);
            return config;
        }
    };

    bool contains(const std::vector<HelpTopicId>& topics, const char* id)
    {
        return std::ranges::find(topics, HelpTopicId{id}) != topics.end();
    }
} // namespace

TEST_CASE("Sample runs in the demo", "[Sample]")
{
    const SampleHost sample;

    REQUIRE(sample.host->pluginState(sampleId()) == PluginState::Running);
}

TEST_CASE("Sample doesn't start without the demo's workspace", "[Sample]")
{
    const SampleHost sample{{.publishWorkspace = false}};

    const auto record = sample.host->plugin(sampleId());
    REQUIRE(record.has_value());
    // NOLINTNEXTLINE(bugprone-unchecked-optional-access)
    REQUIRE(record->state == PluginState::Failed);
}

TEST_CASE("Sample says hello in the workspace", "[Sample]")
{
    SampleHost sample;
    auto* sayHello = sample.action("say-hello");
    REQUIRE(sayHello != nullptr);

    sayHello->trigger();

    REQUIRE(sample.workspace.messages ==
            QStringList{"Hello from the Sample plugin!"});
}

TEST_CASE("Sample's project items go when it stops", "[Sample]")
{
    SampleHost sample;
    auto* addItem = sample.action("add-project-item");
    REQUIRE(addItem != nullptr);

    addItem->trigger();
    addItem->trigger();
    REQUIRE(sample.workspace.projectItems ==
            QStringList{"sample-1.txt", "sample-2.txt"});

    sample.host.reset();

    REQUIRE(sample.workspace.projectItems.isEmpty());
}

TEST_CASE("Sample adds a settings page, a Notification Group and help",
          "[Sample]")
{
    const SampleHost sample;
    auto& app = sample.host->application();

    const auto& pages = app.settingsPageRegistry().settingsPages();
    REQUIRE(std::ranges::any_of(pages, [](const auto& page) {
        return page->group() == HierarchicalId("Sample");
    }));
    REQUIRE(app.notificationManager()
                .group(HierarchicalId("org.aide.demo.sample")("notifications"))
                .has_value());

    const auto topics = sample.host->declaredHelpTopics(sampleId());
    REQUIRE(contains(topics, "org.aide.demo.sample/notes"));
    REQUIRE(contains(topics, "org.aide.demo.sample/settings"));
}

TEST_CASE("Sample adds the Sample Notes Tool Window", "[Sample]")
{
    if (!aide::ApplicationConfig::isAvailable(
            aide::ApplicationConfig::Feature::ToolWindows)) {
        SKIP("aIDE is built without the Tool Windows component");
    }
    const SampleHost sample{{.toolWindows = true}};

    REQUIRE(sample.host->application().toolWindowManager().isRegistered(
        HierarchicalId("org.aide.demo.sample")("notes")));
}

TEST_CASE("Sample speaks the language of the application", "[Sample]")
{
    const SampleHost sample{
        {.language = QLocale{QLocale::German, QLocale::Germany}}};

    const auto* const sayHello = sample.action("say-hello");
    REQUIRE(sayHello != nullptr);
    REQUIRE(sayHello->text() == "Hallo sagen");
}
