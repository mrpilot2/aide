#include <algorithm>
#include <memory>

#include <catch2/catch_test_macros.hpp>

#include <aide/hierarchicalid.hpp>
#include <aide/plugincontext.hpp>
#include <aide/settings/settingspage.hpp>
#include <aide/settings/settingspageregistry.hpp>

#include "inmemorypluginloader.hpp"
#include "mocksettingspage.hpp"
#include "plugincontextfixture.hpp"

using aide::HierarchicalId;
using aide::PluginContext;
using aide::PluginState;
using aide::core::SettingsPagePtr;
using aide::test::InMemoryPlugin;
using aide::test::MockSettingsPage;
using aide::test::PluginContextFixture;

namespace
{
    struct SettingsPagesFixture : PluginContextFixture
    {
        [[nodiscard]] bool isPageRegistered(const SettingsPagePtr& page) const
        {
            return std::ranges::find(settingsPages.settingsPages(), page) !=
                   settingsPages.settingsPages().end();
        }

        const HierarchicalId EDITOR{HierarchicalId("Editor")};
        const HierarchicalId MODELS{HierarchicalId("Tools")("Models")};
    };
} // namespace

TEST_CASE_METHOD(SettingsPagesFixture,
                 "A plugin's settings page is removed after stop(), before "
                 "the plugin is destroyed",
                 "[Plugins][PluginContext]")
{
    const auto page = std::make_shared<MockSettingsPage>(MODELS);
    bool addedInStart{false};
    bool removedWhenDestroyed{false};
    InMemoryPlugin plugin;
    plugin.onDestroy = [&] {
        removedWhenDestroyed = !isPageRegistered(page);
    };
    run(
        [&](PluginContext& given) {
            addedInStart = given.settingsPages().addPage(page);
        },
        plugin);
    REQUIRE(addedInStart);
    REQUIRE(isPageRegistered(page));

    manager->stopPlugins();

    REQUIRE(removedWhenDestroyed);
    REQUIRE_FALSE(logger->hasErrorMentioning("com.acme.a"));
}

TEST_CASE_METHOD(SettingsPagesFixture,
                 "A plugin can remove its own settings page while it runs",
                 "[Plugins][PluginContext]")
{
    const auto page = std::make_shared<MockSettingsPage>(MODELS);
    run();
    REQUIRE(context->settingsPages().addPage(page));

    REQUIRE(context->settingsPages().removePage(MODELS));

    REQUIRE_FALSE(isPageRegistered(page));
}

TEST_CASE_METHOD(SettingsPagesFixture,
                 "A settings page group in use stays with its first page",
                 "[Plugins][PluginContext]")
{
    const auto clientPage = std::make_shared<MockSettingsPage>(EDITOR);
    settingsPages.addPage(clientPage);
    run();

    REQUIRE_FALSE(context->settingsPages().addPage(
        std::make_shared<MockSettingsPage>(EDITOR)));

    REQUIRE(isPageRegistered(clientPage));
    REQUIRE(logger->hasErrorMentioning("com.acme.a"));
    REQUIRE(logger->hasErrorMentioning("Editor"));
    REQUIRE(record(*manager, "com.acme.a").state == PluginState::Running);
}

TEST_CASE_METHOD(SettingsPagesFixture,
                 "A plugin can't take the group of the Plugins page",
                 "[Plugins][PluginContext]")
{
    run();

    REQUIRE_FALSE(context->settingsPages().addPage(
        std::make_shared<MockSettingsPage>(HierarchicalId("Plugins"))));
    REQUIRE(context->settingsPages().addPage(std::make_shared<MockSettingsPage>(
        HierarchicalId("Plugins")("Models"))));

    REQUIRE(logger->hasErrorMentioning("Plugins"));
}

TEST_CASE_METHOD(SettingsPagesFixture,
                 "A plugin can't remove the client's settings pages",
                 "[Plugins][PluginContext]")
{
    const auto clientPage = std::make_shared<MockSettingsPage>(EDITOR);
    settingsPages.addPage(clientPage);
    run();

    REQUIRE_FALSE(context->settingsPages().removePage(EDITOR));

    REQUIRE(isPageRegistered(clientPage));
    REQUIRE(logger->hasErrorMentioning("Editor"));
}

TEST_CASE_METHOD(SettingsPagesFixture,
                 "A plugin can't add settings pages after stop()",
                 "[Plugins][PluginContext]")
{
    const auto page = std::make_shared<MockSettingsPage>(MODELS);
    bool addedLater{true};
    InMemoryPlugin plugin;
    plugin.onDestroy = [&] {
        addedLater = context->settingsPages().addPage(page);
    };
    run({}, plugin);

    manager->stopPlugins();

    REQUIRE_FALSE(addedLater);
    REQUIRE_FALSE(isPageRegistered(page));
}
