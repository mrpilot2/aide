#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <aide/gui/widgets/banner.hpp>
#include <aide/notificationtype.hpp>
#include <aide/plugincontext.hpp>

#include "inmemorypluginloader.hpp"
#include "plugincontextfixture.hpp"

using aide::NotificationType;
using aide::PluginContext;
using aide::test::InMemoryPlugin;
using aide::test::PluginContextFixture;
using aide::widgets::Banner;

TEST_CASE_METHOD(PluginContextFixture,
                 "A plugin's banners are closed after stop(), before the "
                 "plugin is destroyed",
                 "[Plugins][PluginContext]")
{
    Banner* clientBanner =
        bannerHost.addBanner(NotificationType::Information, "Client");
    bool closedWhenDestroyed{false};
    InMemoryPlugin plugin;
    plugin.onDestroy = [&] {
        closedWhenDestroyed =
            bannerHost.banners() == std::vector<Banner*>{clientBanner};
    };
    run(
        [](PluginContext& given) {
            given.banners().addBanner(NotificationType::Warning, "Licence");
        },
        plugin);
    REQUIRE(bannerHost.banners().size() == 2);

    manager->stopPlugins();

    REQUIRE(closedWhenDestroyed);
}

TEST_CASE_METHOD(PluginContextFixture,
                 "A banner the user closed is not closed again",
                 "[Plugins][PluginContext]")
{
    run();
    auto* banner =
        context->banners().addBanner(NotificationType::Warning, "Licence");
    emit banner->closed();
    Banner* clientBanner =
        bannerHost.addBanner(NotificationType::Information, "Client");

    manager->stopPlugins();

    REQUIRE(bannerHost.banners() == std::vector<Banner*>{clientBanner});
}

TEST_CASE_METHOD(PluginContextFixture,
                 "A plugin can't close the client's banners",
                 "[Plugins][PluginContext]")
{
    Banner* clientBanner =
        bannerHost.addBanner(NotificationType::Information, "Client");
    run();

    context->banners().removeBanner(clientBanner);

    REQUIRE(bannerHost.banners() == std::vector<Banner*>{clientBanner});
}

TEST_CASE_METHOD(PluginContextFixture,
                 "A plugin may remove its banner after the user closed it",
                 "[Plugins][PluginContext]")
{
    run();
    auto* banner =
        context->banners().addBanner(NotificationType::Warning, "Licence");
    emit banner->closed();

    context->banners().removeBanner(banner);

    REQUIRE(bannerHost.banners().empty());
    REQUIRE_FALSE(logger->hasErrorMentioning("com.acme.a"));
}
