#include <algorithm>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QIODevice>
#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <QTemporaryDir>
#include <QVersionNumber>

#include <aide/crashsuspect.hpp>
#include <aide/pluginid.hpp>
#include <aide/pluginrecord.hpp>

#include "inmemorypluginloader.hpp"
#include "pluginmanagerfixture.hpp"
#include "plugins/crashmarkers.hpp"
#include "plugins/enabledchoices.hpp"
#include "plugins/pluginmanager.hpp"

using aide::CrashDecision;
using aide::CrashSuspect;
using aide::PluginEntryPoint;
using aide::PluginId;
using aide::PluginStartResult;
using aide::PluginState;
using aide::core::CrashMarkers;
using aide::core::EnabledChoices;
using aide::test::PluginManagerFixture;

namespace
{
    constexpr auto location{"/plugins"};
    // No process holds a lock for these.
    constexpr qint64 firstCrashedPid{1000};

    bool contains(const std::vector<std::string>& events,
                  const std::string& event)
    {
        return std::ranges::find(events, event) != events.end();
    }

    struct CrashFixture : PluginManagerFixture
    {
        CrashFixture()
        {
            REQUIRE(directory.isValid());
            crashRecovery.markers = &markers;
            crashRecovery.decide  = [this](const auto& suspects) {
                asked.push_back(suspects);
                return decisions;
            };
        }

        // The marker of a process that crashed while starting the plugin.
        void leaveMarker(const QString& id, const QString& version = "1.2.3",
                         const QString& time = "2026-12-30T10:00:00.000Z")
        {
            QDir{}.mkpath(markers.directory());
            QFile file{CrashMarkers::markerPath(markers.directory(),
                                                ++lastCrashedPid)};
            REQUIRE(file.open(QIODevice::WriteOnly));
            file.write(QStringLiteral(R"({"pluginId": "%1", "version": "%2", )"
                                      R"("entryPoint": "start", "time": "%3"})")
                           .arg(id, version, time)
                           .toUtf8());
        }

        // Whether files of crashed processes are left; the running one locks
        // its own once it ran plugin code.
        [[nodiscard]] bool markersLeft() const
        {
            const auto own =
                QString::number(QCoreApplication::applicationPid());
            const auto files =
                QDir{markers.directory()}.entryInfoList(QDir::Files);
            return std::ranges::any_of(files, [&own](const QFileInfo& file) {
                return file.completeBaseName() != own;
            });
        }

        [[nodiscard]] std::optional<bool> savedChoice(const QString& id)
        {
            return EnabledChoices{settings}.choice(PluginId{id});
        }

        QTemporaryDir directory;
        CrashMarkers markers{directory.path(), logger};
        std::vector<std::vector<CrashSuspect>> asked;
        std::vector<CrashDecision> decisions;
        qint64 lastCrashedPid{firstCrashedPid};
    };
} // namespace

TEST_CASE_METHOD(CrashFixture,
                 "A stale crash marker names its plugin as Crash Suspect",
                 "[Plugins]")
{
    loader.addPlugin(location, "com.acme.a");
    leaveMarker("com.acme.a");
    const auto manager = createManager();

    static_cast<void>(manager->startPlugins());

    REQUIRE(asked.size() == 1);
    REQUIRE(asked.front().size() == 1);
    const auto& suspect = asked.front().front();
    REQUIRE(suspect.id == PluginId{"com.acme.a"});
    REQUIRE(suspect.name == "Name of com.acme.a");
    REQUIRE(suspect.version == QVersionNumber{1, 2, 3});
    REQUIRE(suspect.entryPoint == PluginEntryPoint::Start);
    REQUIRE(suspect.time.toString(Qt::ISODate) == "2026-12-30T10:00:00Z");
    REQUIRE_FALSE(suspect.required);
    REQUIRE_FALSE(markersLeft());
}

TEST_CASE_METHOD(CrashFixture,
                 "Disabling a Crash Suspect saves the Enabled Choice",
                 "[Plugins]")
{
    loader.addPlugin(location, "com.acme.a");
    leaveMarker("com.acme.a");
    decisions          = {CrashDecision::Disable};
    const auto manager = createManager();

    REQUIRE(manager->startPlugins().empty());

    REQUIRE_FALSE(contains(loader.events(), "load com.acme.a"));
    const auto record = PluginManagerFixture::record(*manager, "com.acme.a");
    REQUIRE(record.state == PluginState::NotRunning);
    REQUIRE_FALSE(record.enabled);
    REQUIRE(record.reason.isEmpty());
    REQUIRE(savedChoice("com.acme.a") == false);
}

TEST_CASE_METHOD(CrashFixture,
                 "A skipped Crash Suspect and its dependents don't run once",
                 "[Plugins]")
{
    loader.addPlugin(location, "com.acme.a");
    loader.addPluginWithFields(
        location, "com.acme.b",
        {{"dependencies", QJsonArray{QJsonObject{{"id", "com.acme.a"}}}}});
    leaveMarker("com.acme.a");
    decisions          = {CrashDecision::SkipThisTime};
    const auto manager = createManager();

    static_cast<void>(manager->startPlugins());

    REQUIRE(loader.events().empty());
    const auto skipped = PluginManagerFixture::record(*manager, "com.acme.a");
    REQUIRE(skipped.state == PluginState::NotRunning);
    REQUIRE(skipped.enabled);
    REQUIRE(skipped.reason == "Skipped after a crash");
    REQUIRE(PluginManagerFixture::record(*manager, "com.acme.b").reason ==
            "Needs Name of com.acme.a, which isn't running");
    REQUIRE_FALSE(savedChoice("com.acme.a").has_value());
    REQUIRE(manager->unexpectedlyNotRunning().empty());

    SECTION("until the user disables and enables it again")
    {
        static_cast<void>(
            manager->applyChoices({{PluginId{"com.acme.a"}, false}}));
        static_cast<void>(
            manager->applyChoices({{PluginId{"com.acme.a"}, true}}));

        REQUIRE(PluginManagerFixture::record(*manager, "com.acme.a").state ==
                PluginState::Running);
        REQUIRE(PluginManagerFixture::record(*manager, "com.acme.b").state ==
                PluginState::Running);
    }
}

TEST_CASE_METHOD(CrashFixture, "A Crash Suspect that is kept enabled runs",
                 "[Plugins]")
{
    loader.addPlugin(location, "com.acme.a");
    leaveMarker("com.acme.a");
    decisions          = {CrashDecision::KeepEnabled};
    const auto manager = createManager();

    static_cast<void>(manager->startPlugins());

    REQUIRE(PluginManagerFixture::record(*manager, "com.acme.a").state ==
            PluginState::Running);
    REQUIRE_FALSE(savedChoice("com.acme.a").has_value());
}

TEST_CASE_METHOD(CrashFixture,
                 "A Required Plugin as Crash Suspect is skipped, not disabled",
                 "[Plugins]")
{
    loader.addPlugin(location, "com.acme.a");
    rules.required = {PluginId{"com.acme.a"}};
    leaveMarker("com.acme.a");
    decisions          = {CrashDecision::Disable};
    const auto manager = createManager();

    const auto notRunning = manager->startPlugins();

    REQUIRE(asked.front().front().required);
    REQUIRE(notRunning.size() == 1);
    REQUIRE(notRunning.front().descriptor.id() == PluginId{"com.acme.a"});
    REQUIRE(notRunning.front().reason == "Skipped after a crash");
    REQUIRE(notRunning.front().enabled);
    REQUIRE_FALSE(savedChoice("com.acme.a").has_value());
    REQUIRE(logger->hasWarningMentioning("can't be disabled"));
}

TEST_CASE_METHOD(CrashFixture, "A missing decision counts as the default one",
                 "[Plugins]")
{
    loader.addPlugin(location, "com.acme.a");
    loader.addPlugin(location, "com.acme.r");
    rules.required = {PluginId{"com.acme.r"}};
    leaveMarker("com.acme.a");
    leaveMarker("com.acme.r");
    const auto manager = createManager();

    static_cast<void>(manager->startPlugins());

    REQUIRE(asked.size() == 1);
    REQUIRE(asked.front().size() == 2);
    REQUIRE(savedChoice("com.acme.a") == false);
    REQUIRE(PluginManagerFixture::record(*manager, "com.acme.r").reason ==
            "Skipped after a crash");
}

TEST_CASE_METHOD(CrashFixture,
                 "Several crashes of one plugin make one Crash Suspect",
                 "[Plugins]")
{
    loader.addPlugin(location, "com.acme.a");
    leaveMarker("com.acme.a", "1.2.3", "2026-12-30T10:00:00.000Z");
    leaveMarker("com.acme.a", "1.2.3", "2026-12-30T11:00:00.000Z");
    const auto manager = createManager();

    static_cast<void>(manager->startPlugins());

    REQUIRE(asked.front().size() == 1);
    REQUIRE(asked.front().front().time.toString(Qt::ISODate) ==
            "2026-12-30T11:00:00Z");
}

TEST_CASE_METHOD(CrashFixture, "A crash marker of another version asks nothing",
                 "[Plugins]")
{
    loader.addPlugin(location, "com.acme.a");
    leaveMarker("com.acme.a", "1.0.0");
    const auto manager = createManager();

    static_cast<void>(manager->startPlugins());

    REQUIRE(asked.empty());
    REQUIRE(logger->hasInfoMentioning("replaced by version 1.2.3"));
    REQUIRE(PluginManagerFixture::record(*manager, "com.acme.a").state ==
            PluginState::Running);
    REQUIRE_FALSE(markersLeft());
}

TEST_CASE_METHOD(CrashFixture,
                 "The crash marker of a removed plugin is deleted silently",
                 "[Plugins]")
{
    leaveMarker("com.acme.gone");
    const auto manager = createManager();

    static_cast<void>(manager->startPlugins());

    REQUIRE(asked.empty());
    REQUIRE_FALSE(logger->hasWarning());
    REQUIRE_FALSE(markersLeft());
}

TEST_CASE_METHOD(CrashFixture,
                 "A failing crash recovery handler leads to the defaults",
                 "[Plugins]")
{
    loader.addPlugin(location, "com.acme.a");
    leaveMarker("com.acme.a");
    crashRecovery.decide = [](const auto&) -> std::vector<CrashDecision> {
        throw std::runtime_error("Oops");
    };
    const auto manager = createManager();

    static_cast<void>(manager->startPlugins());

    REQUIRE(logger->hasErrorMentioning("Oops"));
    REQUIRE(savedChoice("com.acme.a") == false);
}

TEST_CASE_METHOD(CrashFixture, "Every call into plugin code is marked",
                 "[Plugins]")
{
    const auto path = CrashMarkers::markerPath(
        markers.directory(), QCoreApplication::applicationPid());
    std::vector<PluginEntryPoint> marked;
    const auto record = [&] {
        const auto marker = CrashMarkers::read(path);
        REQUIRE(marker.has_value());
        REQUIRE(marker.value().id == PluginId{"com.acme.a"});
        marked.push_back(marker.value().entryPoint);
    };
    loader.addPlugin(location, "com.acme.a",
                     {.onConstruct = record,
                      .onStart =
                          [&](aide::PluginContext&) {
                              record();
                              return PluginStartResult::success();
                          },
                      .onStop       = record,
                      .onDestroy    = {},
                      .loadError    = {},
                      .onCannotStop = [&]() -> std::optional<QString> {
                          record();
                          return std::nullopt;
                      }});
    const auto manager = createManager();

    static_cast<void>(manager->startPlugins());
    REQUIRE_FALSE(QFile::exists(path));
    static_cast<void>(manager->applyChoices({{PluginId{"com.acme.a"}, false}}));

    REQUIRE(marked == std::vector{PluginEntryPoint::Load,
                                  PluginEntryPoint::Start,
                                  PluginEntryPoint::CannotStopQuery,
                                  PluginEntryPoint::Stop});
    REQUIRE_FALSE(QFile::exists(path));
}

TEST_CASE_METHOD(CrashFixture, "Start Without Plugins starts no plugin",
                 "[Plugins]")
{
    loader.addPlugin(location, "com.acme.a");
    loader.addPlugin(location, "com.acme.r");
    rules.required                    = {PluginId{"com.acme.r"}};
    crashRecovery.startWithoutPlugins = true;
    leaveMarker("com.acme.a");
    const auto manager = createManager();

    const auto notRunning = manager->startPlugins();

    REQUIRE(manager->startsWithoutPlugins());
    REQUIRE(loader.events().empty());
    REQUIRE(asked.empty());
    REQUIRE_FALSE(markersLeft());
    REQUIRE(notRunning.size() == 1);
    REQUIRE(notRunning.front().reason == "Started without plugins");
    const auto other = PluginManagerFixture::record(*manager, "com.acme.a");
    REQUIRE(other.state == PluginState::NotRunning);
    REQUIRE(other.reason.isEmpty());
    REQUIRE(manager->unexpectedlyNotRunning().empty());

    SECTION("and applies changed choices only after a restart")
    {
        const auto applied =
            manager->applyChoices({{PluginId{"com.acme.a"}, false}});

        REQUIRE(applied.restartReasons.isEmpty());
        REQUIRE(loader.events().empty());
        REQUIRE(savedChoice("com.acme.a") == false);
        REQUIRE(PluginManagerFixture::record(*manager, "com.acme.a")
                    .restartRequired);

        static_cast<void>(
            manager->applyChoices({{PluginId{"com.acme.a"}, true}}));

        REQUIRE_FALSE(PluginManagerFixture::record(*manager, "com.acme.a")
                          .restartRequired);
    }
}
