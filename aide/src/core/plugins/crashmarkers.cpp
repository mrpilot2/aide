#include "crashmarkers.hpp"

#include <algorithm>
#include <array>
#include <utility>

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QIODevice>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLatin1String>
#include <QLockFile>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTimeZone>

#include <aide/plugindescriptor.hpp>

using aide::PluginEntryPoint;
using aide::core::CrashMarker;
using aide::core::CrashMarkers;

namespace
{
    // The keys of a marker file.
    constexpr QLatin1String pluginIdKey{"pluginId"};
    constexpr QLatin1String versionKey{"version"};
    constexpr QLatin1String entryPointKey{"entryPoint"};
    constexpr QLatin1String timeKey{"time"};

    struct EntryPointName
    {
        PluginEntryPoint entryPoint;
        QLatin1String name;
    };

    constexpr std::array entryPointNames{
        EntryPointName{.entryPoint = PluginEntryPoint::Load,
                       .name       = QLatin1String{"load"}},
        EntryPointName{.entryPoint = PluginEntryPoint::Start,
                       .name       = QLatin1String{"start"}},
        EntryPointName{.entryPoint = PluginEntryPoint::CannotStopQuery,
                       .name       = QLatin1String{"cannotStopReason"}},
        EntryPointName{.entryPoint = PluginEntryPoint::Stop,
                       .name       = QLatin1String{"stop"}}};

    QString nameOf(PluginEntryPoint entryPoint)
    {
        const auto* const it = std::ranges::find(entryPointNames, entryPoint,
                                                 &EntryPointName::entryPoint);
        return it == entryPointNames.end() ? QString{} : QString{it->name};
    }

    std::optional<PluginEntryPoint> entryPointNamed(const QString& name)
    {
        const auto* const it = std::ranges::find_if(
            entryPointNames, [&name](const EntryPointName& entry) {
                return entry.name == name;
            });
        if (it == entryPointNames.end()) { return std::nullopt; }
        return it->entryPoint;
    }

    // The process ID in a marker or lock file name; nothing if it has none.
    std::optional<qint64> pidOf(const QFileInfo& file)
    {
        bool isNumber{false};
        const auto pid = file.completeBaseName().toLongLong(&isNumber);
        if (!isNumber) { return std::nullopt; }
        return pid;
    }
} // namespace

CrashMarkers::Scope::Scope(CrashMarkers* markers)
    : m_markers{markers}
{}

CrashMarkers::Scope::Scope(Scope&& other) noexcept
    : m_markers{std::exchange(other.m_markers, nullptr)}
{}

CrashMarkers::Scope::~Scope()
{
    if (m_markers != nullptr) { m_markers->leave(); }
}

CrashMarkers::CrashMarkers(QString directory, LoggerPtr logger, qint64 pid)
    : m_directory{std::move(directory)}
    , m_logger{std::move(logger)}
    , m_pid{pid}
{}

CrashMarkers::~CrashMarkers()
{
    QFile::remove(markerPath(m_directory, m_pid));
    // Removes the lock file.
    if (m_lock != nullptr) { m_lock->unlock(); }
}

qint64 CrashMarkers::currentPid()
{
    return QCoreApplication::applicationPid();
}

QString CrashMarkers::defaultDirectory()
{
    return QStandardPaths::writableLocation(
               QStandardPaths::AppLocalDataLocation) +
           QStringLiteral("/plugin-markers");
}

QString CrashMarkers::markerPath(const QString& directory, qint64 pid)
{
    return QStringLiteral("%1/%2.json").arg(directory).arg(pid);
}

QString CrashMarkers::lockPath(qint64 pid) const
{
    return QStringLiteral("%1/%2.lock").arg(m_directory).arg(pid);
}

const QString& CrashMarkers::directory() const
{
    return m_directory;
}

std::optional<CrashMarker> CrashMarkers::read(const QString& path)
{
    QFile file{path};
    if (!file.open(QIODevice::ReadOnly)) { return std::nullopt; }
    const auto json = QJsonDocument::fromJson(file.readAll()).object();

    const auto id = PluginId{json.value(QLatin1String{"pluginId"}).toString()};
    const auto version = QVersionNumber::fromString(
        json.value(QLatin1String{"version"}).toString());
    const auto entryPoint =
        entryPointNamed(json.value(QLatin1String{"entryPoint"}).toString());
    const auto time = QDateTime::fromString(
        json.value(QLatin1String{"time"}).toString(), Qt::ISODateWithMs);
    if (id.isEmpty() || !entryPoint) { return std::nullopt; }
    return CrashMarker{.id         = id,
                       .version    = version,
                       .entryPoint = *entryPoint,
                       .time       = time};
}

CrashMarkers::Scope CrashMarkers::enter(const PluginDescriptor& plugin,
                                        PluginEntryPoint entryPoint)
{
    m_calls.push_back({.id         = plugin.id(),
                       .version    = plugin.version(),
                       .entryPoint = entryPoint,
                       .time       = QDateTime::currentDateTimeUtc()});
    update();
    return Scope{this};
}

void CrashMarkers::leave()
{
    if (!m_calls.empty()) { m_calls.pop_back(); }
    update();
}

void CrashMarkers::update()
{
    if (m_calls.empty()) {
        QFile::remove(markerPath(m_directory, m_pid));
        return;
    }
    lock();
    if (write(m_calls.back()) || std::exchange(m_warned, true)) { return; }
    m_logger->warn(
        "Can't write the plugin crash marker {}: a crash in a plugin won't be "
        "attributed to it",
        markerPath(m_directory, m_pid).toStdString());
}

void CrashMarkers::lock()
{
    if (m_lock != nullptr) { return; }
    QDir{}.mkpath(m_directory);
    m_lock = std::make_unique<QLockFile>(lockPath(m_pid));
    // Held as long as the process runs.
    m_lock->setStaleLockTime(0);
    if (!m_lock->tryLock(0)) {
        m_logger->warn(
            "Can't lock the plugin crash marker {}: another instance of the "
            "application may take a crash marker of this one for stale",
            lockPath(m_pid).toStdString());
    }
}

bool CrashMarkers::write(const CrashMarker& marker) const
{
    const QJsonObject json{{pluginIdKey, marker.id.value()},
                           {versionKey, marker.version.toString()},
                           {entryPointKey, nameOf(marker.entryPoint)},
                           {timeKey, marker.time.toString(Qt::ISODateWithMs)}};
    QSaveFile file{markerPath(m_directory, m_pid)};
    if (!file.open(QIODevice::WriteOnly)) { return false; }
    file.write(QJsonDocument{json}.toJson(QJsonDocument::Compact));
    return file.commit();
}

std::vector<CrashMarker> CrashMarkers::takeStale()
{
    const QDir directory{m_directory};
    std::vector<CrashMarker> result;
    const auto files = directory.entryInfoList(
        {QStringLiteral("*.json"), QStringLiteral("*.lock")}, QDir::Files);
    for (const auto& file : files) {
        const auto pid = pidOf(file);
        if (!pid || (*pid == m_pid && m_lock != nullptr)) { continue; }
        const bool isMarker = file.suffix() == QLatin1String{"json"};
        // A lock without a marker is left behind by a crash outside of plugin
        // code; the marker's own entry removes the lock with it.
        if (!isMarker && QFileInfo::exists(markerPath(m_directory, *pid))) {
            continue;
        }

        // Files with the own process ID, before it wrote any, are left by
        // an earlier process that had the same ID; QLockFile would take
        // their lock for the own one.
        const bool isOwnPid = *pid == m_pid;
        QLockFile lock{lockPath(*pid)};
        lock.setStaleLockTime(0);
        // Removes the lock of a process that is gone.
        if (!isOwnPid && !lock.tryLock(0)) { continue; }
        if (isMarker) {
            if (auto marker = read(file.filePath())) {
                result.push_back(std::move(*marker));
            } else {
                m_logger->warn("Ignoring the unusable plugin crash marker {}",
                               file.filePath().toStdString());
            }
            QFile::remove(file.filePath());
        }
        if (isOwnPid) {
            QFile::remove(lockPath(*pid));
        } else {
            // Removes the lock file.
            lock.unlock();
        }
    }
    std::ranges::stable_sort(result, {}, &CrashMarker::time);
    return result;
}
