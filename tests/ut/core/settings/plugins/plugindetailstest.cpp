#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <QStringList>
#include <QUrl>
#include <QVersionNumber>

#include <aide/plugindescriptor.hpp>
#include <aide/pluginrecord.hpp>

#include "pluginrecords.hpp"
#include "settings/plugins/plugindetails.hpp"
#include "settings/plugins/pluginstatus.hpp"

using aide::PluginDependency;
using aide::PluginDescriptor;
using aide::PluginId;
using aide::PluginState;
using aide::core::pluginDetails;
using aide::core::PluginStatusTone;
using aide::test::missingRequiredPlugin;
using aide::test::pluginRecord;
using aide::test::withState;

TEST_CASE("Plugin details show what the Plugin Descriptor declares",
          "[PluginDetails]")
{
    PluginDescriptor::OptionalFields fields;
    fields.description     = "Draws round charts";
    fields.group           = "Charts";
    fields.projectUrl      = QUrl{"https://example.org/pie"};
    fields.docsUrl         = QUrl{"https://example.org/pie/docs"};
    fields.copyright       = "© 2026 Acme";
    fields.license         = "MIT";
    auto record            = pluginRecord("com.acme.pie", "Pie", fields);
    record.required        = true;
    record.restartRequired = true;

    const auto details = pluginDetails(record, {record}, "Diagramme");

    REQUIRE(details.name == "Pie");
    REQUIRE(details.status == "Running");
    REQUIRE(details.tone == PluginStatusTone::Success);
    REQUIRE(details.tags == QStringList{"Required by the application"});
    REQUIRE(details.description == "Draws round charts");
    REQUIRE(details.version == "1.2.3");
    REQUIRE(details.vendor == "Acme");
    REQUIRE(details.group == "Diagramme");
    REQUIRE(details.pluginId == "com.acme.pie");
    REQUIRE(details.projectUrl == QUrl{"https://example.org/pie"});
    REQUIRE(details.docsUrl == QUrl{"https://example.org/pie/docs"});
    REQUIRE(details.copyright == "© 2026 Acme");
    REQUIRE(details.license == "MIT");
    REQUIRE(details.libraryPath == "/plugins/com.acme.pie/libcom.acme.pie.so");
    REQUIRE(details.requiresRestart);
}

TEST_CASE("Plugin details show why a Plugin can't run", "[PluginDetails]")
{
    auto record    = withState(pluginRecord("com.acme.old", "Old"),
                               PluginState::Incompatible, "Built for API 3");
    record.details = {"Built with Qt 6.0.0, this version needs 6.8.2"};

    const auto details = pluginDetails(record, {record}, "Other");

    REQUIRE(details.status == "Incompatible — Built for API 3");
    REQUIRE(details.tone == PluginStatusTone::Warning);
    REQUIRE(details.problems ==
            QStringList{"Built with Qt 6.0.0, this version needs 6.8.2"});
    REQUIRE_FALSE(details.requiresRestart);
}

TEST_CASE("Plugin details list the dependencies with their states",
          "[PluginDetails]")
{
    constexpr int minimumMinor{4};
    PluginDescriptor::OptionalFields fields;
    fields.dependencies = {
        PluginDependency{.id             = PluginId{"com.acme.base"},
                         .minimumVersion = QVersionNumber{1, minimumMinor},
                         .optional       = false},
        PluginDependency{.id             = PluginId{"com.acme.extras"},
                         .minimumVersion = {},
                         .optional       = true},
        PluginDependency{.id             = PluginId{"com.acme.gone"},
                         .minimumVersion = {},
                         .optional       = false}};
    const auto record = pluginRecord("com.acme.pie", "Pie", fields);
    const std::vector all{record, pluginRecord("com.acme.base", "Base"),
                          withState(pluginRecord("com.acme.extras", "Extras"),
                                    PluginState::NotRunning)};

    const auto details = pluginDetails(record, all, "Other");

    REQUIRE(details.dependencies.size() == 3);
    const auto& base = details.dependencies[0];
    REQUIRE(base.name == "Base");
    REQUIRE(base.minimumVersion == QVersionNumber{1, minimumMinor});
    REQUIRE_FALSE(base.optional);
    REQUIRE(base.state == "Running");
    REQUIRE(base.tone == PluginStatusTone::Success);
    const auto& extras = details.dependencies[1];
    REQUIRE(extras.name == "Extras");
    REQUIRE(extras.optional);
    REQUIRE(extras.state == "Disabled");
    REQUIRE(extras.tone == PluginStatusTone::Neutral);
    const auto& gone = details.dependencies[2];
    REQUIRE(gone.name == "com.acme.gone");
    REQUIRE(gone.state == "Not installed");
    REQUIRE(gone.tone == PluginStatusTone::Warning);
}

TEST_CASE("Plugin details list the Plugins that use the Plugin",
          "[PluginDetails]")
{
    const auto usesBase = [](const char* id, const char* name) {
        PluginDescriptor::OptionalFields fields;
        fields.dependencies = {PluginDependency{.id = PluginId{"com.acme.base"},
                                                .minimumVersion = {},
                                                .optional       = true}};
        return pluginRecord(id, name, fields);
    };
    const auto base = pluginRecord("com.acme.base", "Base");
    const std::vector all{base, usesBase("com.acme.zeta", "Zeta"),
                          pluginRecord("com.acme.free", "Free"),
                          usesBase("com.acme.alpha", "Alpha")};

    REQUIRE(pluginDetails(base, all, "Other").dependents ==
            QStringList{"Alpha", "Zeta"});
}

TEST_CASE("Plugin details of a missing Required Plugin show only its ID",
          "[PluginDetails]")
{
    const auto record = missingRequiredPlugin("com.acme.gone");

    const auto details = pluginDetails(record, {record}, "Other");

    REQUIRE(details.name == "com.acme.gone");
    REQUIRE(details.status == "Not running — Not installed");
    REQUIRE(details.version.isEmpty());
    REQUIRE(details.libraryPath.isEmpty());
}
