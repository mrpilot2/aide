#include "pluginmanager.hpp"

#include <algorithm>
#include <concepts>
#include <exception>
#include <iterator>
#include <map>
#include <ranges>
#include <string>
#include <utility>

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFileInfo>

#include <type_traits>

#include "buildvalues.hpp"
#include "plugindescriptorreader.hpp"
#include "pluginloader.hpp"

using aide::PluginDescriptor;
using aide::core::InvalidReason;
using aide::core::PluginLibrary;
using aide::core::PluginManager;
using aide::core::PluginRecord;
using aide::core::RunningApplication;

namespace
{
    class Context : public aide::PluginContext
    {
    public:
        explicit Context(PluginDescriptor descriptor)
            : m_descriptor{std::move(descriptor)}
        {}

        [[nodiscard]] const PluginDescriptor& descriptor() const override
        {
            return m_descriptor;
        }

    private:
        PluginDescriptor m_descriptor;
    };

    // Calls plugin code, which returns the reason if it failed. An exception
    // counts as a failure.
    template <typename Function>
        requires std::same_as<std::invoke_result_t<Function>,
                              std::optional<QString>>
    std::optional<QString> callPlugin(Function function)
    {
        try {
            return function();
        }
        catch (const std::exception& e) {
            return QString::fromUtf8(e.what());
        }
        catch (...) {
            return QStringLiteral("unknown exception");
        }
    }

    std::string idOf(const PluginRecord& record)
    {
        return record.descriptor.id().value().toStdString();
    }

    QString folderOf(const PluginLibrary& library)
    {
        return QFileInfo{library.path}.path();
    }

    // Why each of several plugin libraries in one folder is Invalid.
    InvalidReason severalPluginsReason(const QStringList& paths)
    {
        QStringList names;
        for (const auto& path : paths) {
            names.append(QFileInfo{path}.fileName());
        }
        return {.reason = QCoreApplication::translate(
                              "aide::core::PluginManager",
                              "Its folder holds more than one plugin: %1")
                              .arg(names.join(QStringLiteral(", "))),
                .logText = QStringLiteral("its folder holds more than one "
                                          "plugin: %1")
                               .arg(paths.join(QStringLiteral(", ")))};
    }

    // For the log: what must not be equal, but helps to find out what happened.
    QString originOf(const QJsonObject& buildValues)
    {
        return QStringLiteral("aIDE revision %1, compiler %2")
            .arg(buildValues.value(QLatin1String{"aideRevision"}).toString(),
                 buildValues.value(QLatin1String{"compiler"}).toString());
    }
} // namespace

QString PluginRecord::displayName() const
{
    return descriptor.name().isEmpty() ? QFileInfo{libraryPath}.fileName()
                                       : descriptor.name();
}

PluginManager::PluginManager(PluginLoader& loader,
                             const QStringList& installLocations,
                             RunningApplication application, LoggerPtr logger)
    : m_loader{loader}
    , m_application{std::move(application)}
    , m_requiredValues{withPluginSdk(m_application.buildValues,
                                     m_application.sdk)}
    , m_logger{std::move(logger)}
{
    if (!hasPluginSdk()) {
        m_logger->error(
            "No plugin can run: the application has no Plugin SDK info "
            "(ApplicationConfig::setPluginSdk())");
    }
    for (const auto& location : installLocations) {
        findPlugins(location);
    }
    std::ranges::stable_sort(m_entries, {}, [](const Entry& entry) {
        return entry.record.descriptor.id();
    });
}

PluginManager::~PluginManager()
{
    stopPlugins();
}

bool PluginManager::hasPluginSdk() const
{
    return !m_application.sdk.applicationId.isEmpty();
}

void PluginManager::findPlugins(const QString& installLocation)
{
    m_logger->debug("Looking for plugins in {}", installLocation.toStdString());
    const auto [libraries, misplaced] = m_loader.findLibraries(installLocation);
    if (!misplaced.isEmpty()) {
        m_logger->warn(
            "Ignoring libraries that are not in a folder of their own: {}",
            misplaced.join(QStringLiteral(", ")).toStdString());
    }

    std::map<QString, QStringList> filesByFolder;
    for (const auto& library : libraries) {
        filesByFolder[folderOf(library)].append(library.path);
    }
    for (const auto& library : libraries) {
        addPlugin(library, filesByFolder[folderOf(library)]);
    }
}

void PluginManager::addPlugin(const PluginLibrary& library,
                              const QStringList& folderFiles)
{
    const auto path = library.path.toStdString();
    const auto read = readPluginDescriptor(library.metadata);
    for (const auto& warning : read.warnings) {
        m_logger->warn("Ignoring a field of the plugin {}: {}", path,
                       warning.toStdString());
    }
    if (!read.unknownFields.isEmpty()) {
        m_logger->debug(
            "Ignoring unknown fields of the plugin {}: {}", path,
            read.unknownFields.join(QStringLiteral(", ")).toStdString());
    }

    PluginRecord record{.libraryPath = library.path,
                        .descriptor  = read.descriptor,
                        .state       = PluginState::NotRunning,
                        .reason      = {},
                        .details     = {}};
    std::vector<InvalidReason> invalidReasons;
    if (folderFiles.size() > 1) {
        invalidReasons.push_back(severalPluginsReason(folderFiles));
    }
    std::ranges::copy(read.errors, std::back_inserter(invalidReasons));
    if (invalidReasons.empty()) {
        m_logger->info("Found plugin {} {} in {}", idOf(record),
                       record.descriptor.version().toString().toStdString(),
                       path);
        markIfIncompatible(record, library.metadata, read.format);
    } else {
        QStringList logged;
        for (const auto& [reason, logText] : invalidReasons) {
            record.details.append(reason);
            logged.append(logText);
        }
        record.state  = PluginState::Invalid;
        record.reason = record.details.takeFirst();
        m_logger->error("The plugin {} is invalid: {}", path,
                        logged.join(QStringLiteral("; ")).toStdString());
    }
    m_entries.push_back(
        {.record = std::move(record), .context = nullptr, .plugin = nullptr});
}

void PluginManager::markIfIncompatible(PluginRecord& record,
                                       const QJsonObject& metadata,
                                       int format) const
{
    compareWithApplication(record, metadata);
    if (format <= PLUGIN_DESCRIPTOR_FORMAT) { return; }

    const auto reason = QCoreApplication::translate(
        "aide::core::PluginManager", "Needs a newer version of aIDE");
    // What it was built for tells the user more.
    if (record.state == PluginState::Incompatible) {
        record.details.append(reason);
    } else {
        record.state  = PluginState::Incompatible;
        record.reason = reason;
    }
    m_logger->error(
        "Plugin {} is incompatible: it has the descriptor format {}, this aIDE "
        "knows {}",
        idOf(record), format, PLUGIN_DESCRIPTOR_FORMAT);
}

void PluginManager::compareWithApplication(PluginRecord& record,
                                           const QJsonObject& metadata) const
{
    if (!hasPluginSdk()) {
        record.state = PluginState::Incompatible;
        record.reason =
            QCoreApplication::translate("aide::core::PluginManager",
                                        "%1 isn't set up to run plugins")
                .arg(m_application.displayName);
        return;
    }

    const auto found = metadata.value(QLatin1String{"buildValues"}).toObject();
    if (found.isEmpty()) {
        record.state  = PluginState::Incompatible;
        record.reason = QCoreApplication::translate(
            "aide::core::PluginManager",
            "Doesn't tell which versions of aIDE and Qt it was built for");
        m_logger->error("Plugin {} is incompatible: it has no build values",
                        idOf(record));
        return;
    }

    const auto mismatches = compareBuildValues(m_requiredValues, found);
    if (mismatches.empty()) { return; }

    record.state   = PluginState::Incompatible;
    record.reason  = plainReason(mismatches, m_application.displayName);
    record.details = furtherReasons(mismatches, m_application.displayName);
    QStringList logged;
    for (const auto& mismatch : mismatches) {
        logged.append(logText(mismatch));
    }
    m_logger->error(
        "Plugin {} is incompatible: {} (application: {}; plugin: {})",
        idOf(record), logged.join(QStringLiteral("; ")).toStdString(),
        originOf(m_application.buildValues).toStdString(),
        originOf(found).toStdString());
}

void PluginManager::startPlugins()
{
    for (auto& entry : m_entries) {
        if (entry.record.state == PluginState::NotRunning) { start(entry); }
    }
}

void PluginManager::stopPlugins()
{
    for (auto& entry : std::views::reverse(m_entries)) {
        if (entry.record.state == PluginState::Running) { stop(entry); }
    }
}

std::vector<PluginRecord> PluginManager::plugins() const
{
    std::vector<PluginRecord> result;
    result.reserve(m_entries.size());
    std::ranges::transform(m_entries, std::back_inserter(result),
                           &Entry::record);
    return result;
}

void PluginManager::start(Entry& entry)
{
    QElapsedTimer timer;
    timer.start();
    const auto failure  = tryStart(entry);
    const auto duration = timer.elapsed();

    if (failure) {
        entry.context.reset();
        entry.record.state  = PluginState::Failed;
        entry.record.reason = *failure;
        m_logger->error("Plugin {} failed to start after {} ms: {}",
                        idOf(entry.record), duration, failure->toStdString());
        return;
    }
    entry.record.state = PluginState::Running;
    m_logger->info("Started plugin {} in {} ms", idOf(entry.record), duration);
}

std::optional<QString> PluginManager::tryStart(Entry& entry)
{
    entry.context = std::make_unique<Context>(entry.record.descriptor);

    return callPlugin([&]() -> std::optional<QString> {
        auto loaded = m_loader.load(entry.record.libraryPath);
        if (loaded.plugin == nullptr) { return loaded.error; }

        const auto result = loaded.plugin->start(*entry.context);
        if (!result.succeeded()) { return result.reason(); }

        entry.plugin = std::move(loaded.plugin);
        return std::nullopt;
    });
}

// Changes an element of m_entries, so it isn't const.
// cppcheck-suppress functionConst
void PluginManager::stop(Entry& entry)
{
    // First, so that a stop() that runs an event loop isn't stopped again.
    entry.record.state = PluginState::NotRunning;

    QElapsedTimer timer;
    timer.start();
    const auto failure  = callPlugin([&]() -> std::optional<QString> {
        entry.plugin->stop();
        return std::nullopt;
    });
    const auto duration = timer.elapsed();
    entry.plugin.reset();
    entry.context.reset();

    if (failure) {
        entry.record.state  = PluginState::Failed;
        entry.record.reason = *failure;
        m_logger->error("Plugin {} failed to stop after {} ms: {}",
                        idOf(entry.record), duration, failure->toStdString());
        return;
    }
    m_logger->info("Stopped plugin {} in {} ms", idOf(entry.record), duration);
}
