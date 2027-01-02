#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <aide/applicationconfig.hpp>
#include <aide/crashsuspect.hpp>

#include "capturedmacrolog.hpp"
#include "mockurllauncher.hpp"

using aide::ApplicationConfig;
using aide::test::MockUrlLauncher;

using Feature = ApplicationConfig::Feature;

TEST_CASE("An application config")
{
    SECTION("enables every feature by default")
    {
        const ApplicationConfig config;

        REQUIRE(config.isEnabled(Feature::ViewFullscreenAction));
    }

    SECTION("reflects an explicit override")
    {
        ApplicationConfig config;

        config.setEnabled(Feature::ViewFullscreenAction, false);

        REQUIRE_FALSE(config.isEnabled(Feature::ViewFullscreenAction));
    }

    SECTION("re-enabling a feature restores it")
    {
        ApplicationConfig config;

        config.setEnabled(Feature::ViewFullscreenAction, false);
        config.setEnabled(Feature::ViewFullscreenAction, true);

        REQUIRE(config.isEnabled(Feature::ViewFullscreenAction));
    }

    SECTION("setEnabled chains fluently")
    {
        ApplicationConfig config;

        REQUIRE(&config.setEnabled(Feature::ViewFullscreenAction, false) ==
                &config);
    }

    SECTION("defaults the show-log-in-file-manager feature to disabled")
    {
        const ApplicationConfig config;

        REQUIRE_FALSE(config.isEnabled(Feature::ShowLogInFileManagerAction));
    }

    SECTION(
        "reflects an explicit opt-in for the show-log-in-file-manager "
        "feature")
    {
        ApplicationConfig config;

        config.setEnabled(Feature::ShowLogInFileManagerAction, true);

        REQUIRE(config.isEnabled(Feature::ShowLogInFileManagerAction));
    }

    SECTION("defaults the report-bug feature to disabled")
    {
        const ApplicationConfig config;

        REQUIRE_FALSE(config.isEnabled(Feature::ReportBugAction));
    }

    SECTION("reflects an explicit opt-in for the report-bug feature")
    {
        ApplicationConfig config;

        config.setEnabled(Feature::ReportBugAction, true);

        REQUIRE(config.isEnabled(Feature::ReportBugAction));
    }

    SECTION("a copy carries overrides independently of the original")
    {
        ApplicationConfig original;
        original.setEnabled(Feature::ViewFullscreenAction, false);

        ApplicationConfig copy{original};
        copy.setEnabled(Feature::ViewFullscreenAction, true);

        REQUIRE_FALSE(original.isEnabled(Feature::ViewFullscreenAction));
        REQUIRE(copy.isEnabled(Feature::ViewFullscreenAction));
    }

    SECTION("copy assignment carries overrides independently of the original")
    {
        ApplicationConfig original;
        original.setEnabled(Feature::ViewFullscreenAction, false);

        ApplicationConfig assigned;
        assigned = original;
        assigned.setEnabled(Feature::ViewFullscreenAction, true);

        REQUIRE_FALSE(original.isEnabled(Feature::ViewFullscreenAction));
        REQUIRE(assigned.isEnabled(Feature::ViewFullscreenAction));
    }

    SECTION("has no URL launcher override by default")
    {
        const ApplicationConfig config;

        REQUIRE(config.urlLauncher() == nullptr);
    }

    SECTION("reflects an explicit URL launcher override")
    {
        ApplicationConfig config;
        const auto launcher = std::make_shared<MockUrlLauncher>();

        config.setUrlLauncher(launcher);

        REQUIRE(config.urlLauncher() == launcher);
    }

    SECTION("setUrlLauncher chains fluently")
    {
        ApplicationConfig config;

        REQUIRE(&config.setUrlLauncher(std::make_shared<MockUrlLauncher>()) ==
                &config);
    }

    SECTION(
        "a copy carries the URL launcher override independently of the "
        "original")
    {
        ApplicationConfig original;
        const auto launcher = std::make_shared<MockUrlLauncher>();
        original.setUrlLauncher(launcher);

        ApplicationConfig copy{original};
        copy.setUrlLauncher(nullptr);

        REQUIRE(original.urlLauncher() == launcher);
        REQUIRE(copy.urlLauncher() == nullptr);
    }
}

// AIDE_TEST_TOOL_WINDOWS_BUILT mirrors the AIDE_ENABLE_TOOL_WINDOWS build
// component switch (tests/ut/CMakeLists.txt).
#ifdef AIDE_TEST_TOOL_WINDOWS_BUILT
constexpr bool toolWindowsComponentBuilt{true};
#else
constexpr bool toolWindowsComponentBuilt{false};
#endif

TEST_CASE("An application config's Tool Windows feature")
{
    SECTION("defaults to disabled")
    {
        const ApplicationConfig config;

        REQUIRE_FALSE(config.isEnabled(Feature::ToolWindows));
    }

    SECTION("is available exactly when the build component is built")
    {
        REQUIRE(ApplicationConfig::isAvailable(Feature::ToolWindows) ==
                toolWindowsComponentBuilt);
    }

    SECTION("can be enabled only when the build component is built")
    {
        ApplicationConfig config;

        config.setEnabled(Feature::ToolWindows, true);

        REQUIRE(config.isEnabled(Feature::ToolWindows) ==
                toolWindowsComponentBuilt);
    }

    SECTION("can be disabled again")
    {
        ApplicationConfig config;

        config.setEnabled(Feature::ToolWindows, true);
        config.setEnabled(Feature::ToolWindows, false);

        REQUIRE_FALSE(config.isEnabled(Feature::ToolWindows));
    }
}

// AIDE_TEST_SHARED_AIDE mirrors BUILD_SHARED_LIBS (tests/ut/CMakeLists.txt):
// plugins need a shared aIDE (ADR 0005).
#ifdef AIDE_TEST_SHARED_AIDE
constexpr bool sharedAide{true};
#else
constexpr bool sharedAide{false};
#endif

TEST_CASE("An application config's Plugins feature")
{
    SECTION("defaults to disabled")
    {
        const ApplicationConfig config;

        REQUIRE_FALSE(config.isEnabled(Feature::Plugins));
    }

    SECTION("is available exactly when aIDE is a shared library")
    {
        REQUIRE(ApplicationConfig::isAvailable(Feature::Plugins) == sharedAide);
    }

    SECTION("can be enabled only when aIDE is a shared library")
    {
        const aide::test::CapturedMacroLog log;
        ApplicationConfig config;

        config.setEnabled(Feature::Plugins, true);

        REQUIRE(config.isEnabled(Feature::Plugins) == sharedAide);
        // The warning names the cause.
        const bool warned = log.text().find("static") != std::string::npos;
        REQUIRE(warned != sharedAide);
    }
}

TEST_CASE("An application config's Install Locations")
{
    SECTION("are empty by default")
    {
        const ApplicationConfig config;

        REQUIRE(config.pluginLocations().isEmpty());
    }

    SECTION("keep the order they were added in")
    {
        ApplicationConfig config;

        config.addPluginLocation("/opt/app/plugins")
            .addPluginLocation("plugins");

        REQUIRE(config.pluginLocations() ==
                QStringList{"/opt/app/plugins", "plugins"});
    }
}

TEST_CASE("An application config's Plugin SDK info")
{
    SECTION("is empty by default")
    {
        const ApplicationConfig config;

        REQUIRE(config.pluginSdk().applicationId.isEmpty());
        REQUIRE(config.pluginSdk().pluginApiVersion.isEmpty());
    }

    SECTION("is what was set, also in a copy")
    {
        ApplicationConfig config;
        config.setPluginSdk({.applicationId    = "com.example.myapplication",
                             .pluginApiVersion = "4"});

        const ApplicationConfig copy{config};

        REQUIRE(copy.pluginSdk().applicationId == "com.example.myapplication");
        REQUIRE(copy.pluginSdk().pluginApiVersion == "4");
    }
}

TEST_CASE("An application config's plugin rules are empty by default")
{
    const ApplicationConfig config;

    REQUIRE(config.pluginRules().required.empty());
    REQUIRE_FALSE(config.pluginRules().centralWidgetPlugin);
    REQUIRE(config.pluginRules().disabledByDefault.empty());
    REQUIRE_FALSE(config.pluginRules().filter);
}

TEST_CASE(
    "An application config's plugin rules hold what was set, also in a copy")
{
    const aide::PluginId id{"com.acme.a"};
    const aide::PluginId other{"com.acme.b"};
    ApplicationConfig config;
    config.requirePlugin(id).setPluginDisabledByDefault(other).setPluginFilter(
        [](const aide::PluginDescriptor&) {
            return std::optional<QString>{"No"};
        });

    const ApplicationConfig copy{config};

    REQUIRE(copy.pluginRules().required == std::set{id});
    REQUIRE(copy.pluginRules().disabledByDefault == std::set{other});
    REQUIRE(copy.pluginRules().filter({id, "A", {1, 0, 0}, "Acme"}) ==
            QString{"No"});
}

TEST_CASE("An application config names the last central widget plugin set")
{
    const aide::PluginId first{"com.acme.a"};
    const aide::PluginId last{"com.acme.b"};
    ApplicationConfig config;

    config.setCentralWidgetPlugin(first).setCentralWidgetPlugin(last);

    REQUIRE(config.pluginRules().centralWidgetPlugin == last);
}

TEST_CASE("An application config's Plugin Group names")
{
    ApplicationConfig config;
    config.setPluginGroupDisplayName("Build Tools", "Bauwerkzeuge");

    REQUIRE(config.pluginGroupDisplayName("Build Tools") == "Bauwerkzeuge");
    REQUIRE(config.pluginGroupDisplayName("Importers") == "Importers");
}

TEST_CASE("An application config's Install Locations from the environment")
{
    ApplicationConfig config;
    REQUIRE(config.pluginLocationsFromEnvironment());

    config.setPluginLocationsFromEnvironment(false);

    REQUIRE_FALSE(config.pluginLocationsFromEnvironment());
}

TEST_CASE("An application config's features are always available")
{
    const auto feature = GENERATE(Feature::ViewFullscreenAction,
                                  Feature::ShowLogInFileManagerAction,
                                  Feature::ReportBugAction, Feature::Help);

    REQUIRE(ApplicationConfig::isAvailable(feature));
}

TEST_CASE("An application config's help settings")
{
    SECTION("enable the help feature by default")
    {
        const ApplicationConfig config;

        REQUIRE(config.isEnabled(Feature::Help));
    }

    SECTION("have no Help Base URL by default")
    {
        const ApplicationConfig config;

        REQUIRE(config.helpBaseUrl().isEmpty());
    }

    SECTION("are carried by a copy independently of the original")
    {
        ApplicationConfig original;
        original.setHelpBaseUrl(QUrl("https://x/help"))
            .disableHelpTopic(aide::HelpTopicId{"keymap"});

        ApplicationConfig copy{original};
        copy.setHelpBaseUrl(QUrl("https://y/help"))
            .disableHelpTopic(aide::HelpTopicId{"appearance"});

        REQUIRE(original.helpBaseUrl() == QUrl("https://x/help"));
        REQUIRE_FALSE(
            original.isHelpTopicDisabled(aide::HelpTopicId{"appearance"}));
        REQUIRE(copy.isHelpTopicDisabled(aide::HelpTopicId{"keymap"}));
    }
}

TEST_CASE(
    "An application config's crash recovery settings are off by "
    "default")
{
    const ApplicationConfig config;

    REQUIRE_FALSE(config.crashRecoveryHandler());
    REQUIRE_FALSE(config.startWithoutPlugins());
}

TEST_CASE(
    "An application config's crash recovery settings are what was set, "
    "also in a copy")
{
    ApplicationConfig config;
    config
        .setCrashRecoveryHandler(
            [](const std::vector<aide::CrashSuspect>& suspects) {
                return std::vector<aide::CrashDecision>(
                    suspects.size(), aide::CrashDecision::KeepEnabled);
            })
        .setStartWithoutPlugins(true);

    const ApplicationConfig copy{config};

    REQUIRE(copy.startWithoutPlugins());
    REQUIRE(copy.crashRecoveryHandler()({aide::CrashSuspect{}}) ==
            std::vector{aide::CrashDecision::KeepEnabled});
}
