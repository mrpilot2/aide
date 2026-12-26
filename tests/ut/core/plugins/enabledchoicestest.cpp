#include <optional>

#include <catch2/catch_test_macros.hpp>

#include <aide/hierarchicalid.hpp>
#include <aide/pluginid.hpp>

#include "mocksettings.hpp"
#include "plugins/enabledchoices.hpp"

using aide::HierarchicalId;
using aide::PluginId;
using aide::core::EnabledChoices;
using aide::test::MockSettings;

TEST_CASE("Enabled Choices are saved per plugin", "[Plugins]")
{
    MockSettings settings;
    EnabledChoices choices{settings};
    const PluginId id{"com.acme.a"};

    REQUIRE(choices.choice(id) == std::nullopt);

    choices.save(id, false);
    REQUIRE(choices.choice(id) == false);
    REQUIRE(settings.value(HierarchicalId("PluginChoices")("com.acme.a")) ==
            false);
    REQUIRE(choices.choice(PluginId{"com.acme.b"}) == std::nullopt);

    choices.save(id, true);
    REQUIRE(choices.choice(id) == true);
}
