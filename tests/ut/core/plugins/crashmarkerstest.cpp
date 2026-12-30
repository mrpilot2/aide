#include <memory>

#include <catch2/catch_test_macros.hpp>

#include <QDir>
#include <QFile>
#include <QIODevice>
#include <QString>
#include <QTemporaryDir>
#include <QVersionNumber>

#include <aide/crashsuspect.hpp>
#include <aide/plugindescriptor.hpp>
#include <aide/pluginid.hpp>

#include "plugins/crashmarkers.hpp"
#include "recordinglogger.hpp"

using aide::PluginDescriptor;
using aide::PluginEntryPoint;
using aide::PluginId;
using aide::core::CrashMarkers;
using aide::test::RecordingLogger;

namespace
{
    constexpr qint64 ownPid{4711};
    constexpr qint64 otherPid{4712};

    PluginDescriptor descriptor(const QString& id)
    {
        return PluginDescriptor{PluginId{id}, "Name of " + id,
                                QVersionNumber{1, 2, 3}, "Acme"};
    }

    // The marker in the file; fails the test if there is none.
    aide::core::CrashMarker readMarker(const QString& path)
    {
        const auto marker = CrashMarkers::read(path);
        REQUIRE(marker.has_value());
        return marker.value_or(aide::core::CrashMarker{});
    }

    struct MarkersFixture
    {
        MarkersFixture() { REQUIRE(directory.isValid()); }

        QTemporaryDir directory;
        std::shared_ptr<RecordingLogger> logger{
            std::make_shared<RecordingLogger>()};
        std::unique_ptr<CrashMarkers> markers{std::make_unique<CrashMarkers>(
            directory.path() + "/markers", logger, ownPid)};
    };
} // namespace

TEST_CASE_METHOD(MarkersFixture,
                 "A call into plugin code is marked until it returns",
                 "[Plugins]")
{
    const auto path = CrashMarkers::markerPath(markers->directory(), ownPid);
    {
        const auto scope =
            markers->enter(descriptor("com.acme.a"), PluginEntryPoint::Start);

        const auto marker = readMarker(path);
        REQUIRE(marker.id == PluginId{"com.acme.a"});
        REQUIRE(marker.version == QVersionNumber{1, 2, 3});
        REQUIRE(marker.entryPoint == PluginEntryPoint::Start);
        REQUIRE(marker.time.isValid());
    }

    REQUIRE_FALSE(QFile::exists(path));
}

TEST_CASE_METHOD(MarkersFixture,
                 "A nested call is marked, then the outer one again",
                 "[Plugins]")
{
    const auto path = CrashMarkers::markerPath(markers->directory(), ownPid);
    const auto outer =
        markers->enter(descriptor("com.acme.a"), PluginEntryPoint::Start);
    {
        const auto inner =
            markers->enter(descriptor("com.acme.b"), PluginEntryPoint::Stop);

        REQUIRE(readMarker(path).id == PluginId{"com.acme.b"});
        REQUIRE(readMarker(path).entryPoint == PluginEntryPoint::Stop);
    }

    REQUIRE(readMarker(path).id == PluginId{"com.acme.a"});
    REQUIRE(readMarker(path).entryPoint == PluginEntryPoint::Start);
}

TEST_CASE_METHOD(MarkersFixture, "A clean exit leaves no marker files behind",
                 "[Plugins]")
{
    {
        const auto scope =
            markers->enter(descriptor("com.acme.a"), PluginEntryPoint::Load);
    }
    REQUIRE_FALSE(QDir{markers->directory()}.isEmpty());

    markers.reset();

    REQUIRE(QDir{directory.path() + "/markers"}.isEmpty());
}

TEST_CASE("A marker that no running process holds is stale", "[Plugins]")
{
    MarkersFixture fixture;
    auto& markers = *fixture.markers;
    // No process holds a lock on it.
    QDir{}.mkpath(markers.directory());
    QFile file{CrashMarkers::markerPath(markers.directory(), otherPid)};
    REQUIRE(file.open(QIODevice::WriteOnly));
    file.write(R"({"pluginId": "com.acme.a", "version": "1.2.0", )"
               R"("entryPoint": "cannotStopReason", )"
               R"("time": "2026-12-30T10:00:00.000Z"})");
    file.close();

    const auto stale = markers.takeStale();

    REQUIRE(stale.size() == 1);
    REQUIRE(stale.front().id == PluginId{"com.acme.a"});
    REQUIRE(stale.front().version == QVersionNumber{1, 2, 0});
    REQUIRE(stale.front().entryPoint == PluginEntryPoint::CannotStopQuery);
    REQUIRE(stale.front().time.toString(Qt::ISODate) == "2026-12-30T10:00:00Z");
    REQUIRE(QDir{markers.directory()}.isEmpty());
    REQUIRE(markers.takeStale().empty());
}

TEST_CASE("An unusable stale marker is deleted with a warning", "[Plugins]")
{
    MarkersFixture fixture;
    auto& markers = *fixture.markers;
    QDir{}.mkpath(markers.directory());
    QFile file{CrashMarkers::markerPath(markers.directory(), otherPid)};
    REQUIRE(file.open(QIODevice::WriteOnly));
    file.write("not JSON");
    file.close();

    REQUIRE(markers.takeStale().empty());
    REQUIRE(fixture.logger->hasWarningMentioning("unusable"));
    REQUIRE(QDir{markers.directory()}.isEmpty());
}

TEST_CASE("The marker of a running process isn't stale", "[Plugins]")
{
    MarkersFixture fixture;
    CrashMarkers running{fixture.markers->directory(), fixture.logger,
                         otherPid};
    const auto scope =
        running.enter(descriptor("com.acme.a"), PluginEntryPoint::Start);

    REQUIRE(fixture.markers->takeStale().empty());
    REQUIRE(
        QFile::exists(CrashMarkers::markerPath(running.directory(), otherPid)));
}

TEST_CASE("A marker with the own process ID from an earlier process is stale",
          "[Plugins]")
{
    MarkersFixture fixture;
    auto& markers = *fixture.markers;
    QDir{}.mkpath(markers.directory());
    QFile marker{CrashMarkers::markerPath(markers.directory(), ownPid)};
    REQUIRE(marker.open(QIODevice::WriteOnly));
    marker.write(R"({"pluginId": "com.acme.a", "version": "1.2.3", )"
                 R"("entryPoint": "start", "time": "2026-12-30T10:00:00Z"})");
    marker.close();
    // The earlier process had the same ID, so QLockFile would take its lock
    // for a live one.
    QFile lock{
        QStringLiteral("%1/%2.lock").arg(markers.directory()).arg(ownPid)};
    REQUIRE(lock.open(QIODevice::WriteOnly));
    lock.write(QByteArray::number(ownPid));
    lock.close();

    const auto stale = markers.takeStale();

    REQUIRE(stale.size() == 1);
    REQUIRE(stale.front().id == PluginId{"com.acme.a"});
    REQUIRE(QDir{markers.directory()}.isEmpty());
}
