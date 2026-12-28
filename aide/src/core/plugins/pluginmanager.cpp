#include "pluginmanager.hpp"

#include <algorithm>
#include <concepts>
#include <exception>
#include <iterator>
#include <map>
#include <ranges>
#include <set>
#include <string>
#include <utility>

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFileInfo>

#include <aide/appearancebatch.hpp>
#include <type_traits>

#include "applicationlibraries.hpp"
#include "buildvalues.hpp"
#include "plugindescriptorreader.hpp"
#include "pluginloader.hpp"

using aide::PluginDescriptor;
using aide::PluginId;
using aide::PluginRecord;
using aide::PluginState;
using aide::core::InvalidReason;
using aide::core::ManagedPluginContext;
using aide::core::PluginContextResources;
using aide::core::PluginDescriptorResult;
using aide::core::PluginLibrary;
using aide::core::PluginManager;
using aide::core::RunningApplication;

namespace
{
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

    // Whether nothing is known that keeps the plugin from running.
    bool isUsable(const PluginRecord& record)
    {
        return record.state == PluginState::NotRunning &&
               !record.libraryPath.isEmpty();
    }

    std::string idOf(const PluginRecord& record)
    {
        return record.descriptor.id().value().toStdString();
    }

    QString folderOf(const PluginLibrary& library)
    {
        return QFileInfo{library.path}.path();
    }

    // The last parts of the paths, for the user.
    QString namesOf(const QStringList& paths)
    {
        QStringList names;
        for (const auto& path : paths) {
            names.append(QFileInfo{path}.fileName());
        }
        return names.join(QStringLiteral(", "));
    }

    // Removes the malformed IDs and logs a warning about each one.
    void removeMalformed(std::set<PluginId>& ids, const char* function,
                         const aide::LoggerInterface& logger)
    {
        std::erase_if(ids, [&](const PluginId& id) {
            if (aide::core::isPluginId(id.value())) { return false; }
            logger.warn(
                "Ignoring \"{}\", passed to ApplicationConfig::{}(): not a "
                "valid Plugin ID",
                id.value().toStdString(), function);
            return true;
        });
    }

    // Why each of several plugin libraries in one folder is Invalid.
    InvalidReason severalPluginsReason(const QStringList& paths)
    {
        return {.reason = QCoreApplication::translate(
                              "aide::core::PluginManager",
                              "Its folder holds more than one plugin: %1")
                              .arg(namesOf(paths)),
                .logText = QStringLiteral("its folder holds more than one "
                                          "plugin: %1")
                               .arg(paths.join(QStringLiteral(", ")))};
    }

    // Why each of several copies of a plugin in one Install Location is
    // Invalid.
    InvalidReason severalCopiesReason(const QStringList& folders)
    {
        return {.reason =
                    QCoreApplication::translate("aide::core::PluginManager",
                                                "Installed more than once: %1")
                        .arg(namesOf(folders)),
                .logText = QStringLiteral("its Plugin ID is used more than "
                                          "once in one Install Location: %1")
                               .arg(folders.join(QStringLiteral(", ")))};
    }

    // For the log: what must not be equal, but helps to find out what happened.
    QString originOf(const QJsonObject& buildValues)
    {
        return QStringLiteral("aIDE revision %1, compiler %2")
            .arg(buildValues.value(QLatin1String{"aideRevision"}).toString(),
                 buildValues.value(QLatin1String{"compiler"}).toString());
    }
} // namespace

PluginManager::PluginManager(PluginLoader& loader,
                             const QStringList& installLocations,
                             RunningApplication application, PluginRules rules,
                             EnabledChoices choices,
                             PluginContextResources contextResources,
                             LoggerPtr logger)
    : m_loader{loader}
    , m_application{std::move(application)}
    , m_requiredValues{withPluginSdk(m_application.buildValues,
                                     m_application.sdk)}
    , m_rules{std::move(rules)}
    , m_choices{choices}
    , m_contextResources{std::move(contextResources)}
    , m_logger{std::move(logger)}
{
    if (!hasPluginSdk()) {
        m_logger->error(
            "No plugin can run: the application has no Plugin SDK info "
            "(ApplicationConfig::setPluginSdk())");
    }
    checkRules();
    for (const auto& location : installLocations) {
        findPlugins(location);
    }
    addMissingRequiredPlugins();
    std::ranges::stable_sort(m_entries, {}, [](const Entry& entry) {
        return entry.record.descriptor.id();
    });
}

PluginManager::~PluginManager()
{
    // The application is being destroyed: too late for a receiver to ask it
    // about its plugins.
    blockSignals(true);
    stopPlugins();
}

bool PluginManager::hasPluginSdk() const
{
    return !m_application.sdk.applicationId.isEmpty();
}

void PluginManager::checkRules()
{
    removeMalformed(m_rules.required, "requirePlugin", *m_logger);
    removeMalformed(m_rules.disabledByDefault, "setPluginDisabledByDefault",
                    *m_logger);
    for (const auto& id : m_rules.disabledByDefault) {
        if (isRequired(id)) {
            m_logger->warn(
                "Plugin {} is both required and disabled by default: it runs",
                id.value().toStdString());
        }
    }
}

void PluginManager::addMissingRequiredPlugins()
{
    for (const auto& id : m_rules.required) {
        if (plugin(id)) { continue; }
        m_logger->error("The required plugin {} was not found",
                        id.value().toStdString());
        m_entries.push_back(
            {.record  = {.libraryPath = {},
                         .descriptor  = PluginDescriptor{id, {}, {}, {}},
                         .state       = PluginState::NotRunning,
                         .reason      = QCoreApplication::translate(
                            "aide::core::PluginManager", "Not installed"),
                         .details  = {},
                         .enabled  = isEnabled(id),
                         .required = true},
             .context = nullptr,
             .plugin  = nullptr});
    }
}

bool PluginManager::isRequired(const PluginId& id) const
{
    return m_rules.required.contains(id);
}

bool PluginManager::isEnabled(const PluginId& id) const
{
    const bool enabledByDefault =
        isRequired(id) || !m_rules.disabledByDefault.contains(id);
    if (id.isEmpty()) { return enabledByDefault; }
    return m_choices.choice(id).value_or(enabledByDefault);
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

    std::vector<PluginDescriptorResult> descriptors;
    std::map<QString, QStringList> filesByFolder;
    std::map<PluginId, QStringList> foldersById;
    for (const auto& library : libraries) {
        const auto& read =
            descriptors.emplace_back(readPluginDescriptor(library.metadata));
        const auto& id    = read.descriptor.id();
        const auto folder = folderOf(library);
        auto& foldersOfId = foldersById[id];
        filesByFolder[folder].append(library.path);
        if (!id.isEmpty() && !foldersOfId.contains(folder)) {
            foldersOfId.append(folder);
        }
    }

    std::vector<PluginRecord> found;
    for (std::size_t i = 0; i < libraries.size(); ++i) {
        const auto& library = libraries[i];
        const auto& id      = descriptors[i].descriptor.id();
        const auto copy     = plugin(id);
        if (copy && isUsable(*copy)) {
            logUnusedCopy(id, library.path, copy->libraryPath);
            continue;
        }

        std::vector<InvalidReason> invalidReasons;
        const auto& folderFiles = filesByFolder[folderOf(library)];
        if (folderFiles.size() > 1) {
            invalidReasons.push_back(severalPluginsReason(folderFiles));
        }
        const auto& folders = foldersById[id];
        if (folders.size() > 1) {
            invalidReasons.push_back(severalCopiesReason(folders));
        }
        found.push_back(createRecord(library, descriptors[i], invalidReasons));
    }
    addPlugins(std::move(found));
}

void PluginManager::addPlugins(std::vector<PluginRecord> found)
{
    std::erase_if(found, [this](const PluginRecord& record) {
        const auto& id  = record.descriptor.id();
        const auto copy = plugin(id);
        if (!copy) { return false; }
        if (!isUsable(record)) {
            logUnusedCopy(id, record.libraryPath, copy->libraryPath);
            return true;
        }
        std::erase_if(m_entries, [&](const Entry& entry) {
            if (entry.record.descriptor.id() != id) { return false; }
            logUnusedCopy(id, entry.record.libraryPath, record.libraryPath);
            return true;
        });
        return false;
    });
    for (auto& record : found) {
        m_entries.push_back({.record  = std::move(record),
                             .context = nullptr,
                             .plugin  = nullptr});
    }
}

void PluginManager::logUnusedCopy(const PluginId& id, const QString& path,
                                  const QString& usedPath) const
{
    m_logger->info("Ignoring the copy of plugin {} in {}: using {}",
                   id.value().toStdString(), path.toStdString(),
                   usedPath.toStdString());
}

PluginRecord PluginManager::createRecord(
    const PluginLibrary& library, const PluginDescriptorResult& read,
    std::vector<InvalidReason> invalidReasons) const
{
    const auto path = library.path.toStdString();
    for (const auto& warning : read.warnings) {
        m_logger->warn("Ignoring a field of the plugin {}: {}", path,
                       warning.toStdString());
    }
    if (!read.unknownFields.isEmpty()) {
        m_logger->debug(
            "Ignoring unknown fields of the plugin {}: {}", path,
            read.unknownFields.join(QStringLiteral(", ")).toStdString());
    }
    const auto duplicated = applicationLibrariesIn(library.neighbours);
    if (!duplicated.isEmpty()) {
        m_logger->warn(
            "The folder of the plugin {} contains libraries that it must not "
            "bring, because it uses the application's: {}",
            path, duplicated.join(QStringLiteral(", ")).toStdString());
    }

    PluginRecord record{.libraryPath = library.path,
                        .descriptor  = read.descriptor,
                        .state       = PluginState::NotRunning,
                        .reason      = {},
                        .details     = {},
                        .enabled     = isEnabled(read.descriptor.id()),
                        .required    = isRequired(read.descriptor.id())};
    std::ranges::copy(read.errors, std::back_inserter(invalidReasons));
    if (invalidReasons.empty()) {
        m_logger->info("Found plugin {} {} in {}", idOf(record),
                       record.descriptor.version().toString().toStdString(),
                       path);
        markIfIncompatible(record, library.metadata, read.format);
        applyFilter(record);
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
    return record;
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

void PluginManager::applyFilter(PluginRecord& record) const
{
    if (!isUsable(record) || !m_rules.filter) { return; }
    const auto refusal = m_rules.filter(record.descriptor);
    if (!refusal) { return; }

    if (record.required) {
        m_logger->error(
            "Ignoring that the application's plugin filter refuses the "
            "required plugin {}: {}",
            idOf(record), refusal->toStdString());
        return;
    }
    record.state  = PluginState::Incompatible;
    record.reason = *refusal;
    m_logger->warn("The application's plugin filter refuses the plugin {}: {}",
                   idOf(record), refusal->toStdString());
}

std::vector<PluginRecord> PluginManager::startPlugins()
{
    // Before starting: a plugin's start() may run an event loop, from which the
    // client could call this again.
    if (!std::exchange(m_startRequested, true)) {
        for (auto& entry : m_entries) {
            const auto& record = entry.record;
            if (isUsable(record) && (record.enabled || record.required)) {
                start(entry);
            }
        }
    }

    auto result = plugins();
    std::erase_if(result, [](const PluginRecord& record) {
        return !record.required || record.state == PluginState::Running;
    });
    return result;
}

bool PluginManager::wasStartRequested() const
{
    return m_startRequested;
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

std::optional<PluginRecord> PluginManager::plugin(const PluginId& id) const
{
    if (id.isEmpty()) { return std::nullopt; }
    const auto it = std::ranges::find(m_entries, id, [](const Entry& entry) {
        return entry.record.descriptor.id();
    });
    if (it == m_entries.end()) { return std::nullopt; }
    return it->record;
}

void PluginManager::start(Entry& entry)
{
    // What the plugin adds, or what is removed after it failed, is applied
    // once.
    const AppearanceBatch appearance{m_contextResources.appearanceManager};
    QElapsedTimer timer;
    timer.start();
    const auto failure  = tryStart(entry);
    const auto duration = timer.elapsed();

    if (failure) {
        destroy(entry);
        entry.record.state  = PluginState::Failed;
        entry.record.reason = *failure;
        m_logger->error("Plugin {} failed to start after {} ms: {}",
                        idOf(entry.record), duration, failure->toStdString());
    } else {
        entry.record.state = PluginState::Running;
        m_logger->info("Started plugin {} in {} ms", idOf(entry.record),
                       duration);
    }
    emit pluginStateChanged(entry.record.descriptor.id());
}

std::optional<QString> PluginManager::tryStart(Entry& entry)
{
    entry.context = std::make_unique<ManagedPluginContext>(
        entry.record.descriptor, m_contextResources, ++m_lastStartNumber,
        m_logger);

    return callPlugin([&]() -> std::optional<QString> {
        auto loaded = m_loader.load(entry.record.libraryPath);
        if (loaded.plugin == nullptr) { return loaded.error; }

        // Before start(), so that destroy() destroys it if that fails.
        entry.plugin      = std::move(loaded.plugin);
        const auto result = entry.plugin->start(*entry.context);
        entry.context->endStart();
        if (!result.succeeded()) { return result.reason(); }
        return std::nullopt;
    });
}

void PluginManager::destroy(Entry& entry)
{
    entry.context->removeContributions();
    entry.plugin.reset();
    entry.context.reset();
}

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
    destroy(entry);

    if (failure) {
        entry.record.state  = PluginState::Failed;
        entry.record.reason = *failure;
        m_logger->error("Plugin {} failed to stop after {} ms: {}",
                        idOf(entry.record), duration, failure->toStdString());
    } else {
        m_logger->info("Stopped plugin {} in {} ms", idOf(entry.record),
                       duration);
    }
    emit pluginStateChanged(entry.record.descriptor.id());
}
