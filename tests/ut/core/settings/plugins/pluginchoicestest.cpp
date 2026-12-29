#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <QVersionNumber>

#include <aide/plugindescriptor.hpp>
#include <aide/pluginid.hpp>
#include <aide/pluginrecord.hpp>

#include "pluginrecords.hpp"
#include "settings/plugins/pluginchoices.hpp"

using aide::PluginDependency;
using aide::PluginDescriptor;
using aide::PluginId;
using aide::PluginRecord;
using aide::PluginState;
using aide::core::disablingCascade;
using aide::core::enablingCascade;
using aide::test::disabled;
using aide::test::pluginRecord;
using aide::test::withState;

using Ids = std::vector<PluginId>;

namespace
{
    // A running Plugin with the dependencies.
    PluginRecord dependent(const char* id,
                           std::vector<PluginDependency> dependencies)
    {
        PluginDescriptor::OptionalFields fields;
        fields.dependencies = std::move(dependencies);
        return pluginRecord(id, id, fields);
    }

    PluginDependency needs(const char* id, QVersionNumber minimum = {})
    {
        return {.id             = PluginId{id},
                .minimumVersion = std::move(minimum),
                .optional       = false};
    }

    PluginDependency optionallyNeeds(const char* id)
    {
        return {.id = PluginId{id}, .minimumVersion = {}, .optional = true};
    }
} // namespace

TEST_CASE("Disabling a Plugin stops its running dependents, transitively",
          "[PluginChoices]")
{
    const std::vector<PluginRecord> all{
        pluginRecord("a.core", "Core"),
        dependent("b.charts", {needs("a.core")}),
        dependent("c.pie", {needs("b.charts")}),
        dependent("d.extra", {optionallyNeeds("a.core")}),
        disabled(dependent("e.idle", {needs("a.core")}))};

    const auto cascade = disablingCascade(PluginId{"a.core"}, all);

    REQUIRE(cascade.changed == Ids{PluginId{"a.core"}});
    REQUIRE(cascade.stopped == Ids{PluginId{"b.charts"}, PluginId{"c.pie"}});
    REQUIRE(cascade.cannotRun.empty());
}

TEST_CASE("Enabling a Plugin enables its disabled dependencies too",
          "[PluginChoices]")
{
    const std::vector<PluginRecord> all{
        disabled(pluginRecord("a.core", "Core")),
        disabled(dependent("b.charts", {needs("a.core")})),
        disabled(dependent("c.pie", {needs("b.charts")})),
        disabled(pluginRecord("d.extra", "Extra"))};

    const auto cascade = enablingCascade(PluginId{"c.pie"}, all, {});

    REQUIRE(cascade.changed ==
            Ids{PluginId{"c.pie"}, PluginId{"b.charts"}, PluginId{"a.core"}});
    REQUIRE(cascade.stopped.empty());
    REQUIRE(cascade.cannotRun.empty());
}

TEST_CASE("Enabling a Plugin leaves out dependencies enabled or pending",
          "[PluginChoices]")
{
    const std::vector<PluginRecord> all{
        disabled(pluginRecord("a.core", "Core")),
        pluginRecord("b.base", "Base"),
        disabled(dependent("c.pie", {needs("a.core"), needs("b.base"),
                                     optionallyNeeds("d.extra")})),
        disabled(pluginRecord("d.extra", "Extra"))};

    const auto cascade =
        enablingCascade(PluginId{"c.pie"}, all, {{PluginId{"a.core"}, true}});

    REQUIRE(cascade.changed == Ids{PluginId{"c.pie"}});
}

TEST_CASE("Enabling a Plugin names the dependencies that can't run",
          "[PluginChoices]")
{
    const std::vector<PluginRecord> all{
        withState(pluginRecord("a.broken", "Broken"), PluginState::Invalid),
        withState(pluginRecord("b.failed", "Failed"), PluginState::Failed),
        pluginRecord("c.old", "Old"),
        disabled(dependent("d.pie",
                           {needs("a.broken"), needs("b.failed"),
                            needs("c.old", {2, 0, 0}), needs("e.missing")}))};

    const auto cascade = enablingCascade(PluginId{"d.pie"}, all, {});

    REQUIRE(cascade.changed == Ids{PluginId{"d.pie"}});
    REQUIRE(cascade.cannotRun == Ids{PluginId{"a.broken"}, PluginId{"b.failed"},
                                     PluginId{"c.old"}, PluginId{"e.missing"}});
}
