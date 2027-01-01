// The Sample Companion plugin started by the Plugin Test Host together with
// the Sample plugin it depends on, against a stand-in for the demo's
// workspace.
#include <algorithm>
#include <memory>
#include <tuple>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <QAction>
#include <QFileInfo>
#include <QLocale>
#include <QString>
#include <QStringList>

#include <AideDemoPluginSdk/pluginsdkinfo.hpp>
#include <aide/actionregistryinterface.hpp>
#include <aide/application.hpp>
#include <aide/applicationconfig.hpp>
#include <aide/helptopicid.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/plugindescriptor.hpp>
#include <aide/pluginid.hpp>
#include <aide/pluginrecord.hpp>
#include <aide/plugintesthost.hpp>
#include <aide/registration.hpp>
#include <aide/servicepublisherinterface.hpp>
#include <aide/settings/settingspage.hpp>
#include <aide/settings/settingspageregistry.hpp>
#include <demo/workspaceservice.hpp>

using aide::HelpTopicId;
using aide::HierarchicalId;
using aide::PluginId;
using aide::PluginState;
using aide::PluginTestHost;
using aide::Registration;

namespace
{
    const PluginId& companionId()
    {
        static const PluginId id{"org.aide.demo.sample-companion"};
        return id;
    }

    const PluginId& sampleId()
    {
        static const PluginId id{"org.aide.demo.sample"};
        return id;
    }

    class StandInWorkspace : public demo::WorkspaceService
    {
    public:
        void showMessage(const QString& text) override { messages << text; }

        Registration registerProjectItem(const QString& /*name*/) override
        {
            return Registration{};
        }

        QStringList messages;
    };

    // The plugin folders under test, without Sample's if withSample is
    // false.
    QStringList pluginFolders(bool withSample)
    {
        auto folders = aide::pluginsUnderTest();
        if (!withSample) {
            folders.removeIf([](const QString& folder) {
                return QFileInfo{folder}.fileName() == sampleId().value();
            });
        }
        return folders;
    }

    // Sets the language of the applications created while it exists.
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

    // Sample and its Companion running against the stand-in, in English
    // unless told otherwise.
    struct HostOptions
    {
        bool withSample{true};
        QLocale language{QLocale::English, QLocale::UnitedStates};
    };

    struct CompanionHost
    {
        explicit CompanionHost(const HostOptions& options = {})
            : language{options.language}
            , host{std::make_unique<PluginTestHost>(
                  pluginFolders(options.withSample), aidedemo::pluginSdkInfo(),
                  config())}
        {
            host->services().publish<demo::WorkspaceService>(workspace);
            std::ignore = host->startPlugins();
        }

        [[nodiscard]] QAction* action(const char* name) const
        {
            const auto found = host->application().actionRegistry()->action(
                HierarchicalId("org.aide.demo.sample-companion")(name));
            return found.value_or(nullptr);
        }

        [[nodiscard]] aide::PluginDescriptor descriptor() const
        {
            const auto record = host->plugin(companionId());
            REQUIRE(record.has_value());
            // NOLINTNEXTLINE(bugprone-unchecked-optional-access)
            return record->descriptor;
        }

        LanguageGuard language;
        // Outlives the host, which stops the plugins.
        StandInWorkspace workspace;
        std::unique_ptr<PluginTestHost> host;

    private:
        static aide::ApplicationConfig config()
        {
            aide::Application::disableLoggingToConsole();
            aide::ApplicationConfig config;
            config.setEnabled(aide::ApplicationConfig::Feature::ToolWindows,
                              false);
            return config;
        }
    };

    bool contains(const std::vector<HelpTopicId>& topics, const char* id)
    {
        return std::ranges::find(topics, HelpTopicId{id}) != topics.end();
    }
} // namespace

TEST_CASE("Sample Companion runs with Sample", "[SampleCompanion]")
{
    const CompanionHost companion;

    REQUIRE(companion.host->pluginState(sampleId()) == PluginState::Running);
    REQUIRE(companion.host->pluginState(companionId()) == PluginState::Running);
}

TEST_CASE("Sample Companion needs a restart and has no help site of its own",
          "[SampleCompanion]")
{
    const CompanionHost companion;

    const auto descriptor = companion.descriptor();
    REQUIRE(descriptor.requiresRestart());
    REQUIRE(descriptor.helpBaseUrl().isEmpty());
}

TEST_CASE("Sample Companion depends on Sample and optionally on a missing ID",
          "[SampleCompanion]")
{
    const CompanionHost companion;

    const auto descriptor    = companion.descriptor();
    const auto& dependencies = descriptor.dependencies();
    REQUIRE(dependencies.size() == 2);
    REQUIRE(std::ranges::any_of(dependencies, [](const auto& dependency) {
        return dependency.id == sampleId() && !dependency.optional;
    }));
    // No plugin has that ID, yet the Companion runs.
    REQUIRE(std::ranges::any_of(dependencies, [&companion](const auto& dep) {
        return dep.optional && !companion.host->plugin(dep.id).has_value();
    }));
}

TEST_CASE("Sample Companion doesn't run without Sample", "[SampleCompanion]")
{
    const CompanionHost companion{{.withSample = false}};

    const auto record = companion.host->plugin(companionId());
    REQUIRE(record.has_value());
    // NOLINTNEXTLINE(bugprone-unchecked-optional-access)
    REQUIRE(record->state != PluginState::Running);
    // NOLINTNEXTLINE(bugprone-unchecked-optional-access)
    REQUIRE_FALSE(record->reason.isEmpty());
}

TEST_CASE("Sample Companion adds lines to Sample's note", "[SampleCompanion]")
{
    const CompanionHost companion;
    auto* addLine  = companion.action("add-line");
    auto* showNote = companion.action("show-note");
    REQUIRE(addLine != nullptr);
    REQUIRE(showNote != nullptr);

    addLine->trigger();
    addLine->trigger();
    showNote->trigger();

    REQUIRE(companion.workspace.messages ==
            QStringList{"Added by the Sample Companion plugin.\n"
                        "Added by the Sample Companion plugin."});
}

TEST_CASE("Sample Companion adds a settings page", "[SampleCompanion]")
{
    const CompanionHost companion;

    const auto& pages =
        companion.host->application().settingsPageRegistry().settingsPages();
    REQUIRE(std::ranges::any_of(pages, [](const auto& page) {
        return page->group() == HierarchicalId("Sample Companion");
    }));
}

TEST_CASE("Sample Companion's Help Topics open on the demo's help site",
          "[SampleCompanion]")
{
    const CompanionHost companion;

    const auto topics = companion.host->application().declaredHelpTopics();
    REQUIRE(contains(topics, "org.aide.demo.sample-companion/overview"));
    REQUIRE(contains(topics, "org.aide.demo.sample-companion/settings"));
    REQUIRE(companion.host->declaredHelpTopics(companionId()).empty());
}

TEST_CASE("Sample Companion speaks the language of the application",
          "[SampleCompanion]")
{
    const CompanionHost companion{
        {.language = QLocale{QLocale::German, QLocale::Germany}}};

    const auto* const addLine = companion.action("add-line");
    REQUIRE(addLine != nullptr);
    REQUIRE(addLine->text() == "Zeile zur Beispielnotiz hinzufügen");
}
