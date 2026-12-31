#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <QUrl>

#include <aide/applicationconfig.hpp>
#include <aide/helptopicid.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/pluginid.hpp>
#include <aide/settings/settingspageregistry.hpp>

#include "help/showhelpusecase.hpp"
#include "mocksettingspage.hpp"
#include "mockurllauncher.hpp"
#include "recordinglogger.hpp"

using aide::ApplicationConfig;
using aide::HelpTopicId;
using aide::PluginId;
using aide::core::SettingsPageRegistry;
using aide::core::ShowHelpUseCase;
using aide::test::MockSettingsPage;
using aide::test::MockUrlLauncher;
using aide::test::RecordingLogger;

using Feature = ApplicationConfig::Feature;
using Topics  = std::vector<HelpTopicId>;

namespace
{
    const PluginId OWN_SITE{"com.acme.a"};
    const PluginId CLIENT_SITE{"com.acme.b"};

    // A use case with the running plugins com.acme.a, whose help site is
    // https://help.acme.example/a, and com.acme.b without one.
    struct Fixture
    {
        explicit Fixture(ApplicationConfig config = clientConfig())
            : useCase{std::move(config), launcher, logger, registry}
        {
            useCase.addPlugin(OWN_SITE, QUrl{"https://help.acme.example/a"});
            useCase.addPlugin(CLIENT_SITE, QUrl{});
        }

        static ApplicationConfig clientConfig()
        {
            ApplicationConfig config;
            config.setHelpBaseUrl(QUrl{"https://x/help"});
            return config;
        }

        [[nodiscard]] std::string lastUrl() const
        {
            return launcher->lastRequestedUrl.value_or("");
        }

        void addPageWithTopic(const char* topic)
        {
            auto page = std::make_shared<MockSettingsPage>(
                aide::HierarchicalId("Page")("Plugin"));
            page->setHelpTopicId(HelpTopicId{topic});
            registry.addPage(page);
        }

        std::shared_ptr<MockUrlLauncher> launcher{
            std::make_shared<MockUrlLauncher>()};
        std::shared_ptr<RecordingLogger> logger{
            std::make_shared<RecordingLogger>()};
        SettingsPageRegistry registry;
        ShowHelpUseCase useCase;
    };

    // Help on, Plugins on, no client Help Base URL.
    ApplicationConfig pluginsOnlyConfig()
    {
        ApplicationConfig config;
        config.setEnabled(Feature::Plugins, true);
        return config;
    }
} // namespace

TEST_CASE("A plugin's Help Topic opens on the plugin's help site",
          "[ShowHelpUseCase][Plugins]")
{
    const Fixture fixture;

    REQUIRE(fixture.useCase.showHelp(HelpTopicId{"com.acme.a/import/csv"}));
    REQUIRE(fixture.lastUrl() == "https://help.acme.example/a/import/csv/");

    REQUIRE(fixture.useCase.showHelp(HelpTopicId{"com.acme.a/import"}, "dxf"));
    REQUIRE(fixture.lastUrl() == "https://help.acme.example/a/import/#dxf");
}

TEST_CASE(
    "A plugin's Help Topic opens on the client's help site without the "
    "plugin's Help Base URL",
    "[ShowHelpUseCase][Plugins]")
{
    const Fixture fixture;

    REQUIRE(fixture.useCase.showHelp(HelpTopicId{"com.acme.b/export"}));
    REQUIRE(fixture.lastUrl() == "https://x/help/com.acme.b/export/");
}

TEST_CASE("A plugin's settings page opens on the plugin's help site",
          "[ShowHelpUseCase][Plugins]")
{
    Fixture fixture;
    fixture.addPageWithTopic("com.acme.a/settings");

    REQUIRE(fixture.useCase.showHelp(HelpTopicId{"com.acme.a/settings"}));
    REQUIRE(fixture.lastUrl() == "https://help.acme.example/a/settings/");
    REQUIRE(fixture.useCase.declaredHelpTopics(OWN_SITE) ==
            Topics{HelpTopicId{"com.acme.a/settings"}});
}

TEST_CASE("The owner of a Help Topic is found after the client's remap",
          "[ShowHelpUseCase][Plugins]")
{
    auto config = Fixture::clientConfig();
    config
        .remapHelpTopic(HelpTopicId{"com.acme.a/import"}, HelpTopicId{"import"})
        .remapHelpTopic(HelpTopicId{"keymap"}, HelpTopicId{"com.acme.a/keys"});
    const Fixture fixture{config};

    REQUIRE(fixture.useCase.showHelp(HelpTopicId{"com.acme.a/import"}));
    REQUIRE(fixture.lastUrl() == "https://x/help/import/");

    REQUIRE(fixture.useCase.showHelp(HelpTopicId{"keymap"}));
    REQUIRE(fixture.lastUrl() == "https://help.acme.example/a/keys/");
}

TEST_CASE("A disabled plugin Help Topic is not available",
          "[ShowHelpUseCase][Plugins]")
{
    auto config = Fixture::clientConfig();
    config.disableHelpTopic(HelpTopicId{"com.acme.a/import"});
    const Fixture fixture{config};

    REQUIRE_FALSE(
        fixture.useCase.isHelpAvailable(HelpTopicId{"com.acme.a/import"}));
    REQUIRE_FALSE(fixture.useCase.showHelp(HelpTopicId{"com.acme.a/import"}));
    REQUIRE_FALSE(fixture.launcher->lastRequestedUrl.has_value());
}

TEST_CASE("A stopped plugin's Help Topics no longer open on its help site",
          "[ShowHelpUseCase][Plugins]")
{
    Fixture fixture;
    fixture.useCase.declarePluginHelpTopic(OWN_SITE,
                                           HelpTopicId{"com.acme.a/import"});

    fixture.useCase.removePlugin(OWN_SITE);

    REQUIRE(fixture.useCase.showHelp(HelpTopicId{"com.acme.a/import"}));
    REQUIRE(fixture.lastUrl() == "https://x/help/com.acme.a/import/");
    REQUIRE(fixture.useCase.declaredHelpTopics().empty());
    REQUIRE(fixture.useCase.declaredHelpTopics(OWN_SITE).empty());
}

TEST_CASE(
    "Help with plugins and without a client Help Base URL opens plugin "
    "Help Topics only",
    "[ShowHelpUseCase][Plugins]")
{
    if (!ApplicationConfig::isAvailable(Feature::Plugins)) {
        SKIP("Plugins need a shared aIDE");
    }
    const Fixture fixture{pluginsOnlyConfig()};

    REQUIRE(fixture.useCase.isHelpActive());
    REQUIRE_FALSE(fixture.useCase.hasHelpContents());
    REQUIRE_FALSE(fixture.useCase.showHelpContents());
    REQUIRE_FALSE(fixture.useCase.isHelpAvailable(HelpTopicId{"keymap"}));
    REQUIRE_FALSE(
        fixture.useCase.isHelpAvailable(HelpTopicId{"com.acme.b/export"}));
}

TEST_CASE("Context Help without a client Help Base URL opens a plugin topic",
          "[ShowHelpUseCase][Plugins]")
{
    const Fixture fixture{pluginsOnlyConfig()};

    REQUIRE(fixture.useCase.showContextHelp(HelpTopicId{"com.acme.a/import"}));
    REQUIRE(fixture.lastUrl() == "https://help.acme.example/a/import/");
}

TEST_CASE(
    "Context Help without a client Help Base URL does nothing without "
    "a plugin topic",
    "[ShowHelpUseCase][Plugins]")
{
    const Fixture fixture{pluginsOnlyConfig()};

    REQUIRE_FALSE(fixture.useCase.showContextHelp(HelpTopicId{"keymap"}));
    REQUIRE_FALSE(fixture.useCase.showContextHelp(HelpTopicId{}));
    REQUIRE_FALSE(fixture.launcher->lastRequestedUrl.has_value());
}

TEST_CASE(
    "Help without plugins and without a client Help Base URL is "
    "inactive",
    "[ShowHelpUseCase][Plugins]")
{
    const Fixture fixture{ApplicationConfig{}};

    REQUIRE_FALSE(fixture.useCase.isHelpActive());
    REQUIRE_FALSE(ShowHelpUseCase::isHelpActive(ApplicationConfig{}));
    REQUIRE_FALSE(ShowHelpUseCase::hasHelpContents(ApplicationConfig{}));
}

TEST_CASE("Plugin Help Topics need Feature::Help", "[ShowHelpUseCase][Plugins]")
{
    auto config = pluginsOnlyConfig();
    config.setEnabled(Feature::Help, false);
    const Fixture fixture{config};

    REQUIRE_FALSE(fixture.useCase.isHelpActive());
    REQUIRE_FALSE(
        fixture.useCase.isHelpAvailable(HelpTopicId{"com.acme.a/import"}));
    REQUIRE_FALSE(
        fixture.useCase.showContextHelp(HelpTopicId{"com.acme.a/import"}));
}

TEST_CASE("The declared Help Topics are listed by the site they open on",
          "[ShowHelpUseCase][Plugins]")
{
    auto config = Fixture::clientConfig();
    config.remapHelpTopic(HelpTopicId{"com.acme.a/moved"},
                          HelpTopicId{"moved"});
    Fixture fixture{config};
    fixture.useCase.declarePluginHelpTopic(OWN_SITE,
                                           HelpTopicId{"com.acme.a/import"});
    fixture.useCase.declarePluginHelpTopic(OWN_SITE,
                                           HelpTopicId{"com.acme.a/moved"});
    fixture.useCase.declarePluginHelpTopic(CLIENT_SITE,
                                           HelpTopicId{"com.acme.b/export"});

    REQUIRE(fixture.useCase.declaredHelpTopics() ==
            Topics{HelpTopicId{"com.acme.b/export"}, HelpTopicId{"moved"}});
    REQUIRE(fixture.useCase.declaredHelpTopics(OWN_SITE) ==
            Topics{HelpTopicId{"com.acme.a/import"}});
    REQUIRE(fixture.useCase.declaredHelpTopics(CLIENT_SITE).empty());
    REQUIRE(fixture.useCase.declaredHelpTopics(PluginId{"com.acme.c"}).empty());
}

TEST_CASE("A declared plugin Help Topic is not warned about in Context Help",
          "[ShowHelpUseCase][Plugins]")
{
    Fixture fixture;
    fixture.useCase.declarePluginHelpTopic(OWN_SITE,
                                           HelpTopicId{"com.acme.a/import"});
    const auto linesBefore = fixture.logger->lines().size();

    REQUIRE(fixture.useCase.showContextHelp(HelpTopicId{"com.acme.a/import"}));
    REQUIRE(fixture.logger->lines().size() == linesBefore);
}
