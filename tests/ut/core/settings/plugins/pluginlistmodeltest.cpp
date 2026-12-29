#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <QSignalSpy>
#include <QString>
#include <QStringList>

#include <aide/pluginrecord.hpp>

#include "pluginrecords.hpp"
#include "settings/plugins/pluginlistmodel.hpp"
#include "settings/plugins/pluginstatus.hpp"

using aide::PluginId;
using aide::PluginRecord;
using aide::PluginState;
using aide::core::PluginListModel;
using aide::core::PluginStatusTone;
using aide::test::disabled;
using aide::test::missingRequiredPlugin;
using aide::test::pluginRecord;
using aide::test::withState;

namespace
{
    QString groupName(const QString& group)
    {
        if (group == "Charts") { return "Diagramme"; }
        return group;
    }

    // "Section: plugin, plugin | Section: plugin" for the whole model.
    QString outline(const PluginListModel& model)
    {
        QStringList sections;
        for (int row = 0; row < model.rowCount(); ++row) {
            const auto section = model.index(row, 0);
            QStringList names;
            for (int child = 0; child < model.rowCount(section); ++child) {
                names << model.index(child, 0, section).data().toString();
            }
            sections << section.data().toString() + ": " + names.join(", ");
        }
        return sections.join(" | ");
    }

    QModelIndex rowOf(const PluginListModel& model, const QString& id)
    {
        return model.indexOf(PluginId{id});
    }
} // namespace

TEST_CASE("The plugin list shows Plugin Groups alphabetically, Other last",
          "[PluginListModel]")
{
    PluginListModel model{groupName};

    model.setPlugins({pluginRecord("com.acme.zeta", "Zeta"),
                      pluginRecord("com.acme.bar", "Bar", "Tools"),
                      pluginRecord("com.acme.pie", "Pie", "Charts"),
                      pluginRecord("com.acme.axe", "Axe", "Tools"),
                      pluginRecord("com.acme.alpha", "Alpha")});

    REQUIRE(outline(model) ==
            "Diagramme: Pie | Tools: Axe, Bar | Other: Alpha, Zeta");
}

TEST_CASE(
    "The plugin list shows plugins that can't run under Needs attention "
    "first",
    "[PluginListModel]")
{
    PluginListModel model{groupName};

    model.setPlugins({pluginRecord("com.acme.running", "Running"),
                      disabled(pluginRecord("com.acme.disabled", "Disabled")),
                      withState(pluginRecord("com.acme.idle", "Idle"),
                                PluginState::NotRunning),
                      withState(pluginRecord("com.acme.failed", "Failed"),
                                PluginState::Failed, "start() failed"),
                      withState(pluginRecord("com.acme.invalid", "Invalid"),
                                PluginState::Invalid, "No vendor"),
                      withState(pluginRecord("com.acme.old", "Old", "Tools"),
                                PluginState::Incompatible, "Built for API 3"),
                      withState(pluginRecord("com.acme.needy", "Needy"),
                                PluginState::NotRunning,
                                "Needs Charts, which is disabled")});

    REQUIRE(outline(model) ==
            "Needs attention: Failed, Invalid, Needy, Old | "
            "Other: Disabled, Idle, Running");
}

// Kept apart from the ordering test above: a missing plugin shows its
// lowercase id, whose place among capitalised names depends on the locale.
TEST_CASE("A missing Required Plugin is listed under Needs attention",
          "[PluginListModel]")
{
    PluginListModel model{groupName};

    model.setPlugins({pluginRecord("com.acme.running", "Running"),
                      missingRequiredPlugin("com.acme.gone")});

    REQUIRE(outline(model) ==
            "Needs attention: com.acme.gone | Other: Running");
}

TEST_CASE("A plugin row shows version and vendor", "[PluginListModel]")
{
    PluginListModel model{groupName};
    model.setPlugins({pluginRecord("com.acme.running", "Running"),
                      missingRequiredPlugin("com.acme.gone")});

    const auto running = rowOf(model, "com.acme.running");
    REQUIRE(running.data(PluginListModel::VersionRole).toString() == "1.2.3");
    REQUIRE(running.data(PluginListModel::VendorRole).toString() == "Acme");
    REQUIRE(rowOf(model, "com.acme.gone")
                .data(PluginListModel::VersionRole)
                .toString()
                .isEmpty());
}

TEST_CASE("A plugin row shows its status in the tone of its Plugin State",
          "[PluginListModel]")
{
    struct Expected
    {
        PluginRecord record;
        // Read through the structured binding, which cppcheck doesn't see.
        // cppcheck-suppress unusedStructMember
        QString status;
        // cppcheck-suppress unusedStructMember
        PluginStatusTone tone{PluginStatusTone::Neutral};
    };
    const auto [record, status, tone] = GENERATE(
        Expected{pluginRecord("com.acme.running", "Running"), "Running",
                 PluginStatusTone::Success},
        Expected{disabled(pluginRecord("com.acme.disabled", "Disabled")),
                 "Disabled", PluginStatusTone::Neutral},
        Expected{withState(pluginRecord("com.acme.failed", "Failed"),
                           PluginState::Failed, "start() failed"),
                 "Failed — start() failed", PluginStatusTone::Error},
        Expected{withState(pluginRecord("com.acme.invalid", "Invalid"),
                           PluginState::Invalid, "No vendor"),
                 "Invalid — No vendor", PluginStatusTone::Warning},
        Expected{withState(pluginRecord("com.acme.old", "Old"),
                           PluginState::Incompatible, "Built for API 3"),
                 "Incompatible — Built for API 3", PluginStatusTone::Warning},
        Expected{withState(pluginRecord("com.acme.needy", "Needy"),
                           PluginState::NotRunning,
                           "Needs Charts, which is disabled"),
                 "Not running — Needs Charts, which is disabled",
                 PluginStatusTone::Warning},
        Expected{withState(pluginRecord("com.acme.idle", "Idle"),
                           PluginState::NotRunning),
                 "Not running", PluginStatusTone::Neutral},
        Expected{missingRequiredPlugin("com.acme.gone"),
                 "Not running — Not installed", PluginStatusTone::Warning});

    PluginListModel model{groupName};
    model.setPlugins({record});

    const auto row = model.indexOf(record.descriptor.id());
    REQUIRE(row.data(PluginListModel::StatusRole).toString() == status);
    REQUIRE(row.data(PluginListModel::ToneRole).value<PluginStatusTone>() ==
            tone);
}

TEST_CASE("A Required Plugin's row says who requires it", "[PluginListModel]")
{
    auto byClient       = pluginRecord("com.acme.core", "Core");
    byClient.required   = true;
    auto byPlugin       = pluginRecord("com.acme.base", "Base");
    byPlugin.required   = true;
    byPlugin.requiredBy = {PluginId{"com.acme.core"}};

    PluginListModel model{groupName};
    model.setPlugins(
        {byClient, byPlugin, pluginRecord("com.acme.free", "Free")});

    const auto tags = [&model](const char* id) {
        return rowOf(model, id).data(PluginListModel::TagsRole).toStringList();
    };
    REQUIRE(tags("com.acme.core") ==
            QStringList{"Required by the application"});
    REQUIRE(tags("com.acme.base") == QStringList{"Required by Core"});
    REQUIRE(tags("com.acme.free").isEmpty());
}

TEST_CASE("The page search filters plugins and drops empty sections",
          "[PluginListModel]")
{
    PluginListModel model{groupName};
    model.setPlugins(
        {pluginRecord("com.acme.pie", "Pie", "Charts", "Draws round charts"),
         pluginRecord("org.other.grep", "Grep", "Tools"),
         withState(pluginRecord("com.acme.old", "Old"),
                   PluginState::Incompatible, "Built for API 3")});

    SECTION("by name")
    {
        model.setFilter("gre");
        REQUIRE(outline(model) == "Tools: Grep");
    }
    SECTION("by Plugin ID")
    {
        model.setFilter("org.other");
        REQUIRE(outline(model) == "Tools: Grep");
    }
    SECTION("by vendor, description and group in any case")
    {
        model.setFilter("ROUND");
        REQUIRE(outline(model) == "Diagramme: Pie");
        model.setFilter("diagramme");
        REQUIRE(outline(model) == "Diagramme: Pie");
        model.setFilter("tools");
        REQUIRE(outline(model) == "Tools: Grep");
        // Every test plugin's vendor is Acme.
        model.setFilter("acme");
        REQUIRE(outline(model) ==
                "Needs attention: Old | Diagramme: Pie | Tools: Grep");
    }
    SECTION("by library file")
    {
        model.setFilter("libcom.acme.old.so");
        REQUIRE(outline(model) == "Needs attention: Old");
    }
    SECTION("with every word")
    {
        model.setFilter("acme charts");
        REQUIRE(outline(model) == "Diagramme: Pie");
    }
    SECTION("cleared")
    {
        model.setFilter("nothing like it");
        REQUIRE(model.rowCount() == 0);
        model.setFilter("");
        REQUIRE(model.rowCount() == 3);
    }
}

TEST_CASE("The plugin list keeps its filter when the plugins change",
          "[PluginListModel]")
{
    PluginListModel model{groupName};
    model.setPlugins({pluginRecord("com.acme.pie", "Pie")});
    model.setFilter("grep");

    model.setPlugins({pluginRecord("com.acme.pie", "Pie"),
                      pluginRecord("org.other.grep", "Grep")});

    REQUIRE(outline(model) == "Other: Grep");
}

TEST_CASE("The plugin list hands out the record behind a row",
          "[PluginListModel]")
{
    PluginListModel model{groupName};
    model.setPlugins({pluginRecord("com.acme.pie", "Pie")});

    const auto record = model.recordAt(rowOf(model, "com.acme.pie"));
    REQUIRE((record.has_value() && record->descriptor.name() == "Pie"));
    REQUIRE_FALSE(model.recordAt(model.index(0, 0)).has_value());
    REQUIRE_FALSE(rowOf(model, "com.acme.unknown").isValid());
}

TEST_CASE("The settings search finds the plugin list by plugin names",
          "[PluginListModel]")
{
    PluginListModel model{groupName};
    model.setPlugins({pluginRecord("com.acme.pie", "Pie Charts"),
                      pluginRecord("org.other.grep", "Grep")});

    REQUIRE(model.matchesAnyName({"charts"}));
    REQUIRE_FALSE(model.matchesAnyName({"acme"}));
    REQUIRE(model.namesScore({"grep"}) > model.namesScore({"pie"}));
    REQUIRE(model.namesScore({"acme"}) == 0.0);
}

TEST_CASE("A plugin row's check box shows its Enabled Choice",
          "[PluginListModel]")
{
    auto required     = pluginRecord("com.acme.core", "Core");
    required.required = true;
    required.enabled  = false;
    PluginListModel model{groupName};
    model.setPlugins({pluginRecord("com.acme.pie", "Pie"),
                      disabled(pluginRecord("com.acme.bar", "Bar")), required});

    const auto checked = [&model](const char* id) {
        return rowOf(model, id).data(Qt::CheckStateRole).toInt() == Qt::Checked;
    };
    const auto checkable = [&model](const char* id) {
        return model.flags(rowOf(model, id)).testFlag(Qt::ItemIsUserCheckable);
    };
    REQUIRE(checked("com.acme.pie"));
    REQUIRE_FALSE(checked("com.acme.bar"));
    REQUIRE(checked("com.acme.core"));
    REQUIRE(checkable("com.acme.pie"));
    REQUIRE_FALSE(checkable("com.acme.core"));
}

TEST_CASE("Clicking a check box asks for the choice and changes nothing",
          "[PluginListModel]")
{
    PluginListModel model{groupName};
    model.setPlugins({pluginRecord("com.acme.pie", "Pie")});
    const QSignalSpy spy{&model, &PluginListModel::enabledChoiceRequested};

    REQUIRE_FALSE(model.setData(rowOf(model, "com.acme.pie"), Qt::Unchecked,
                                Qt::CheckStateRole));

    REQUIRE(spy.size() == 1);
    REQUIRE(spy.at(0).at(0).value<PluginId>() == PluginId{"com.acme.pie"});
    REQUIRE_FALSE(spy.at(0).at(1).toBool());
    REQUIRE(model.pendingChoices().empty());
}

TEST_CASE("A pending choice shows in the check box and a tag",
          "[PluginListModel]")
{
    PluginListModel model{groupName};
    model.setPlugins({pluginRecord("com.acme.pie", "Pie")});

    model.setPendingChoice(PluginId{"com.acme.pie"}, false);

    const auto row = rowOf(model, "com.acme.pie");
    REQUIRE(row.data(Qt::CheckStateRole).toInt() == Qt::Unchecked);
    REQUIRE(row.data(PluginListModel::TagsRole).toStringList() ==
            QStringList{"changed, not applied"});

    SECTION("switching it back drops it")
    {
        model.setPendingChoice(PluginId{"com.acme.pie"}, true);
        REQUIRE(model.pendingChoices().empty());
    }
    SECTION("it is dropped once the Plugin has that Enabled Choice")
    {
        model.setPlugins({disabled(pluginRecord("com.acme.pie", "Pie"))});
        REQUIRE(model.pendingChoices().empty());
    }
}

TEST_CASE("A plugin row says when a restart is required", "[PluginListModel]")
{
    auto record            = pluginRecord("com.acme.pie", "Pie");
    record.restartRequired = true;
    PluginListModel model{groupName};
    model.setPlugins({record});

    REQUIRE(rowOf(model, "com.acme.pie")
                .data(PluginListModel::TagsRole)
                .toStringList() == QStringList{"restart required"});
}
