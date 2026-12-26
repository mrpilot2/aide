#include <catch2/catch_test_macros.hpp>

#include <aide/application.hpp>
#include <aide/applicationconfig.hpp>
#include <aide/pluginlistinterface.hpp>
#include <aide/pluginrecord.hpp>

#include "toolwindowtestfixture.hpp"

// Real plugins are tested in ut.aide.plugins, built with a shared aIDE only.
#ifndef AIDE_TEST_SHARED_AIDE
using aide::ApplicationConfig;
using aide::test::ToolWindowTestApplication;

TEST_CASE("An application with a static aIDE runs without plugins",
          "[Application][Plugins]")
{
    ToolWindowTestApplication application{
        ToolWindowTestApplication::prepare(false)
            .setEnabled(ApplicationConfig::Feature::Plugins, true)
            .addPluginLocation("plugins")};

    REQUIRE_FALSE(application.app.config().isEnabled(
        ApplicationConfig::Feature::Plugins));

    REQUIRE(application.app.startPlugins().empty());
    REQUIRE(application.app.plugins().plugins().empty());
    application.showMainWindow();
}
#endif
