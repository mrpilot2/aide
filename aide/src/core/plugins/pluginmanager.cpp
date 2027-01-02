#include "pluginmanager.hpp"

#include <algorithm>
#include <concepts>
#include <deque>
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

using aide::CrashDecision;
using aide::CrashSuspect;
using aide::PluginDescriptor;
using aide::PluginEntryPoint;
using aide::PluginId;
using aide::PluginRecord;
using aide::PluginState;
using aide::core::CrashMarker;
using aide::core::CrashMarkers;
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

    // Whether the plugin is usable and starts, unless a dependency keeps it
    // from running.
    bool isStartable(const PluginRecord& record)
    {
        return isUsable(record) && (record.enabled || record.required);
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
                             LoggerPtr logger, CrashRecovery crashRecovery)
    : m_loader{loader}
    , m_application{std::move(application)}
    , m_requiredValues{withPluginSdk(m_application.buildValues,
                                     m_application.sdk)}
    , m_rules{std::move(rules)}
    , m_choices{choices}
    , m_contextResources{std::move(contextResources)}
    , m_logger{std::move(logger)}
    , m_crashRecovery{std::move(crashRecovery)}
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
    requireDependenciesOfRequiredPlugins();
    for (auto& entry : m_entries) {
        entry.enabledAtStart = entry.record.enabled;
    }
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
    if (m_rules.centralWidgetPlugin) {
        // Checked with the Required Plugins, under its own name.
        std::set ids{*m_rules.centralWidgetPlugin};
        removeMalformed(ids, "setCentralWidgetPlugin", *m_logger);
        if (ids.empty()) {
            m_rules.centralWidgetPlugin.reset();
        } else {
            m_rules.required.insert(*m_rules.centralWidgetPlugin);
        }
    }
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

std::optional<std::size_t> PluginManager::indexOf(const PluginId& id) const
{
    if (id.isEmpty()) { return std::nullopt; }
    const auto it = std::ranges::find(m_entries, id, [](const Entry& entry) {
        return entry.record.descriptor.id();
    });
    if (it == m_entries.end()) { return std::nullopt; }
    return static_cast<std::size_t>(std::distance(m_entries.begin(), it));
}

PluginManager::Entry* PluginManager::find(const PluginId& id)
{
    const auto index = indexOf(id);
    return index ? &m_entries[*index] : nullptr;
}

const PluginManager::Entry* PluginManager::find(const PluginId& id) const
{
    const auto index = indexOf(id);
    return index ? &m_entries[*index] : nullptr;
}

void PluginManager::requireDependenciesOfRequiredPlugins()
{
    for (const auto& required : m_rules.required) {
        std::set<PluginId> visited{required};
        std::deque<PluginId> queue{required};
        while (!queue.empty()) {
            const auto* current = find(queue.front());
            queue.pop_front();
            if (current == nullptr) { continue; }
            for (const auto& dependency :
                 current->record.descriptor.dependencies()) {
                if (dependency.optional ||
                    !visited.insert(dependency.id).second) {
                    continue;
                }
                queue.push_back(dependency.id);
                auto* needed = find(dependency.id);
                if (needed == nullptr || isRequired(dependency.id)) {
                    continue;
                }
                needed->record.required = true;
                needed->record.requiredBy.push_back(required);
            }
        }
    }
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

std::vector<std::size_t> PluginManager::startableDependencies(
    std::size_t index) const
{
    const auto& record = m_entries[index].record;
    if (!isStartable(record)) { return {}; }
    std::vector<std::size_t> result;
    for (const auto& dependency : record.descriptor.dependencies()) {
        const auto found = indexOf(dependency.id);
        if (found && isStartable(m_entries[*found].record)) {
            result.push_back(*found);
        }
    }
    return result;
}

std::vector<std::size_t> PluginManager::cycleThrough(std::size_t start) const
{
    // Breadth first, so that the shortest cycle is named.
    // Only a node found before has an entry, which gives operator[] nothing
    // to add.
    std::map<std::size_t, std::size_t> previous;
    std::deque<std::size_t> queue{start};
    while (!queue.empty()) {
        const auto current = queue.front();
        queue.pop_front();
        for (const auto next : startableDependencies(current)) {
            if (next == start) {
                std::vector<std::size_t> cycle{start};
                for (auto at = current; at != start; at = previous[at]) {
                    cycle.push_back(at);
                }
                std::ranges::reverse(std::ranges::subrange(
                    std::next(cycle.begin()), cycle.end()));
                cycle.push_back(start);
                return cycle;
            }
            if (previous.try_emplace(next, current).second) {
                queue.push_back(next);
            }
        }
    }
    return {};
}

void PluginManager::failCycles()
{
    std::vector<std::pair<std::size_t, std::vector<std::size_t>>> cycles;
    for (std::size_t i = 0; i < m_entries.size(); ++i) {
        auto cycle = cycleThrough(i);
        if (!cycle.empty()) { cycles.emplace_back(i, std::move(cycle)); }
    }
    for (const auto& [index, cycle] : cycles) {
        QStringList names;
        QStringList ids;
        for (const auto member : cycle) {
            names.append(m_entries[member].record.displayName());
            ids.append(m_entries[member].record.descriptor.id().value());
        }
        auto& record  = m_entries[index].record;
        record.state  = PluginState::Failed;
        record.reason = QCoreApplication::translate("aide::core::PluginManager",
                                                    "Dependency cycle: %1")
                            .arg(names.join(QStringLiteral(" → ")));
        m_logger->error("Plugin {} doesn't run: Dependency cycle: {}",
                        idOf(record),
                        ids.join(QStringLiteral(" → ")).toStdString());
        emit pluginStateChanged(record.descriptor.id());
    }
}

std::vector<PluginManager::Entry*> PluginManager::startOrder()
{
    // Kahn's algorithm; the entries are sorted by Plugin ID, so the smallest
    // ready index is the smallest Plugin ID. Without cycles, which are Failed,
    // every entry is ordered.
    std::vector<std::size_t> waiting(m_entries.size(), 0);
    std::vector<std::vector<std::size_t>> dependents(m_entries.size());
    for (std::size_t i = 0; i < m_entries.size(); ++i) {
        for (const auto dependency : startableDependencies(i)) {
            ++waiting[i];
            dependents[dependency].push_back(i);
        }
    }
    std::set<std::size_t> ready;
    for (std::size_t i = 0; i < m_entries.size(); ++i) {
        if (waiting[i] == 0) { ready.insert(i); }
    }

    std::vector<Entry*> order;
    while (!ready.empty()) {
        const auto next = *ready.begin();
        ready.erase(ready.begin());
        order.push_back(&m_entries[next]);
        for (const auto dependent : dependents[next]) {
            if (--waiting[dependent] == 0) { ready.insert(dependent); }
        }
    }
    return order;
}

namespace
{
    // Why the dependency keeps a dependent from running, with "%1" for its
    // name.
    PluginManager::Blocker blocker(const char* text,
                                   const aide::PluginRecord& dependency,
                                   bool byUserChoice)
    {
        return {.reason = QCoreApplication::translate(
                              "aide::core::PluginManager", text)
                              .arg(dependency.displayName()),
                .logText = QString::fromUtf8(text).arg(
                    dependency.descriptor.id().value()),
                .byUserChoice = byUserChoice};
    }

    PluginManager::Blocker wrongVersionBlocker(
        const aide::PluginRecord& found,
        const aide::PluginDependency& dependency)
    {
        const auto& minimum = dependency.minimumVersion;
        const auto& version = found.descriptor.version();
        const auto name     = found.displayName();
        const auto id       = found.descriptor.id().value();
        if (version.majorVersion() == minimum.majorVersion()) {
            return {
                .reason =
                    QCoreApplication::translate("aide::core::PluginManager",
                                                "Needs %1 ≥ %2, found %3")
                        .arg(name, minimum.toString(), version.toString()),
                .logText = QStringLiteral("Needs %1 ≥ %2, found %3")
                               .arg(id, minimum.toString(), version.toString()),
                .byUserChoice = false};
        }
        const auto next =
            QVersionNumber{minimum.majorVersion() + 1, 0, 0}.toString();
        return {
            .reason =
                QCoreApplication::translate("aide::core::PluginManager",
                                            "Needs %1 ≥ %2 and < %3, found %4")
                    .arg(name, minimum.toString(), next, version.toString()),
            .logText =
                QStringLiteral("Needs %1 ≥ %2 and < %3, found %4")
                    .arg(id, minimum.toString(), next, version.toString()),
            .byUserChoice = false};
    }

    // Why a dependency in a state that is neither Running nor NotRunning
    // keeps its dependents from running.
    const char* blockingStateText(PluginState state)
    {
        switch (state) {
        case PluginState::Invalid:
            return QT_TRANSLATE_NOOP("aide::core::PluginManager",
                                     "Needs %1, which is invalid");
        case PluginState::Incompatible:
            return QT_TRANSLATE_NOOP("aide::core::PluginManager",
                                     "Needs %1, which is incompatible");
        case PluginState::Failed:
        case PluginState::NotRunning:
        case PluginState::Running:
            break;
        }
        return QT_TRANSLATE_NOOP("aide::core::PluginManager",
                                 "Needs %1, which failed");
    }

    // What the state of a Required Plugin that isn't running means, for the
    // log.
    const char* notRunningLogText(PluginState state)
    {
        switch (state) {
        case PluginState::Invalid:
            return "it is invalid";
        case PluginState::Incompatible:
            return "it is incompatible";
        case PluginState::Failed:
            return "it failed";
        case PluginState::NotRunning:
        case PluginState::Running:
            break;
        }
        return "it doesn't run";
    }
} // namespace

std::optional<PluginManager::Blocker> PluginManager::whyBlocked(
    const Entry& entry) const
{
    for (const auto& dependency : entry.record.descriptor.dependencies()) {
        if (dependency.optional) { continue; }
        const auto* found = find(dependency.id);
        if (found == nullptr || found->record.libraryPath.isEmpty()) {
            const auto* const text = QT_TRANSLATE_NOOP(
                "aide::core::PluginManager", "Needs %1, which isn't installed");
            return Blocker{
                .reason = QCoreApplication::translate(
                              "aide::core::PluginManager", text)
                              .arg(dependency.id.value()),
                .logText = QString::fromUtf8(text).arg(dependency.id.value()),
                .byUserChoice = false};
        }

        const auto& record = found->record;
        if (record.state != PluginState::Invalid &&
            !dependency.accepts(record.descriptor.version())) {
            return wrongVersionBlocker(record, dependency);
        }
        if (record.state == PluginState::Running) { continue; }
        if (record.state != PluginState::NotRunning) {
            return blocker(blockingStateText(record.state), record, false);
        }
        if (!record.enabled && !record.required) {
            return blocker(QT_TRANSLATE_NOOP("aide::core::PluginManager",
                                             "Needs %1, which is disabled"),
                           record, true);
        }
        return blocker(QT_TRANSLATE_NOOP("aide::core::PluginManager",
                                         "Needs %1, which isn't running"),
                       record, found->blockedByUserChoice);
    }
    return std::nullopt;
}

aide::core::DependencyIds PluginManager::usedDependencies(
    const Entry& entry) const
{
    DependencyIds used;
    for (const auto& dependency : entry.record.descriptor.dependencies()) {
        const auto id = dependency.id.value().toStdString();
        // whyBlocked() made sure that the required ones run.
        if (!dependency.optional) {
            used.insert(id);
            continue;
        }
        const auto* found = find(dependency.id);
        if (found == nullptr || found->record.state != PluginState::Running) {
            m_logger->debug(
                "Plugin {} starts without its optional dependency {}, which "
                "isn't running",
                idOf(entry.record), id);
            continue;
        }
        const auto& version = found->record.descriptor.version();
        if (!dependency.accepts(version)) {
            m_logger->warn(
                "Plugin {} starts without its optional dependency {}: it needs "
                "version {} or a later {}.x, found {}",
                idOf(entry.record), id,
                dependency.minimumVersion.toString().toStdString(),
                dependency.minimumVersion.majorVersion(),
                version.toString().toStdString());
            continue;
        }
        used.insert(id);
    }
    return used;
}

void PluginManager::block(Entry& entry, const Blocker& blocker) const
{
    auto& record              = entry.record;
    record.reason             = blocker.reason;
    entry.blockedByUserChoice = blocker.byUserChoice;
    const auto why            = blocker.logText.toStdString();
    if (record.required) {
        m_logger->error("The required plugin {} doesn't run: {}", idOf(record),
                        why);
    } else if (blocker.byUserChoice) {
        m_logger->info("Plugin {} doesn't run: {}", idOf(record), why);
    } else {
        m_logger->warn("Plugin {} doesn't run: {}", idOf(record), why);
    }
}

void PluginManager::logRequiredNotRunning() const
{
    for (const auto& entry : m_entries) {
        const auto& record = entry.record;
        // A missing or blocked one was logged already.
        if (!record.required || record.state == PluginState::Running ||
            record.state == PluginState::NotRunning) {
            continue;
        }
        m_logger->error("The required plugin {} isn't running: {}",
                        idOf(record), notRunningLogText(record.state));
    }
}

std::vector<PluginRecord> PluginManager::startPlugins()
{
    // Before starting: a plugin's start() may run an event loop, from which the
    // client could call this again.
    if (!std::exchange(m_startRequested, true)) {
        if (m_crashRecovery.startWithoutPlugins) {
            startNoPlugin();
        } else {
            recoverFromCrash();
            startStartable();
            logRequiredNotRunning();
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

namespace
{
    const char* logNameOf(PluginEntryPoint entryPoint)
    {
        switch (entryPoint) {
        case PluginEntryPoint::Load:
            return "loading it";
        case PluginEntryPoint::Start:
            return "starting it";
        case PluginEntryPoint::CannotStopQuery:
            return "asking whether it can stop";
        case PluginEntryPoint::Stop:
            return "stopping it";
        }
        return "running it";
    }

    CrashDecision defaultDecision(const CrashSuspect& suspect)
    {
        return suspect.required ? CrashDecision::SkipThisTime
                                : CrashDecision::Disable;
    }
} // namespace

void PluginManager::startNoPlugin()
{
    if (m_crashRecovery.markers != nullptr) {
        static_cast<void>(m_crashRecovery.markers->takeStale());
    }
    m_logger->info("Starting without plugins");
    for (auto& entry : m_entries) {
        auto& record = entry.record;
        // A missing one keeps saying that it isn't installed.
        if (!record.required || !isUsable(record)) { continue; }
        record.reason = QCoreApplication::translate("aide::core::PluginManager",
                                                    "Started without plugins");
        // As if the user disabled it: the user or the client chose to start
        // without plugins, which needs no notification.
        entry.blockedByUserChoice = true;
        m_logger->warn(
            "The required plugin {} doesn't run: the application started "
            "without plugins",
            idOf(record));
        emit pluginStateChanged(record.descriptor.id());
    }
}

void PluginManager::recoverFromCrash()
{
    if (m_crashRecovery.markers == nullptr) { return; }
    const auto found = crashSuspects(m_crashRecovery.markers->takeStale());
    if (found.empty()) { return; }

    std::vector<CrashSuspect> suspects;
    suspects.reserve(found.size());
    std::ranges::transform(found, std::back_inserter(suspects),
                           &FoundSuspect::suspect);
    const auto decisions = decide(suspects);
    for (std::size_t i = 0; i < found.size(); ++i) {
        auto& entry = m_entries[found[i].index];
        auto decision =
            i < decisions.size() ? decisions[i] : defaultDecision(suspects[i]);
        if (decision == CrashDecision::Disable && entry.record.required) {
            m_logger->warn(
                "Skipping the required plugin {} instead of disabling it after "
                "the crash: it can't be disabled",
                idOf(entry.record));
            decision = CrashDecision::SkipThisTime;
        }
        apply(decision, entry);
    }
}

std::vector<PluginManager::FoundSuspect> PluginManager::crashSuspects(
    const std::vector<CrashMarker>& markers) const
{
    std::vector<FoundSuspect> result;
    for (const auto& marker : markers) {
        const auto id    = marker.id.value().toStdString();
        const auto index = indexOf(marker.id);
        if (!index || m_entries[*index].record.libraryPath.isEmpty()) {
            m_logger->debug(
                "Ignoring the crash marker of plugin {}: it is no longer "
                "installed",
                id);
            continue;
        }
        const auto& record = m_entries[*index].record;
        if (record.descriptor.version() != marker.version) {
            m_logger->info(
                "The application closed unexpectedly while {} plugin {} {}, "
                "which has been replaced by version {} since",
                logNameOf(marker.entryPoint), id,
                marker.version.toString().toStdString(),
                record.descriptor.version().toString().toStdString());
            continue;
        }
        m_logger->warn(
            "The application closed unexpectedly at {} while {} plugin {} {}",
            marker.time.toString(Qt::ISODateWithMs).toStdString(),
            logNameOf(marker.entryPoint), id,
            marker.version.toString().toStdString());
        if (!isStartable(record)) { continue; }

        const auto known =
            std::ranges::find(result, *index, &FoundSuspect::index);
        // The markers are oldest first: the last crash is named.
        const CrashSuspect suspect{.id         = marker.id,
                                   .name       = record.displayName(),
                                   .version    = marker.version,
                                   .entryPoint = marker.entryPoint,
                                   .time       = marker.time,
                                   .required   = record.required};
        if (known == result.end()) {
            result.push_back({.index = *index, .suspect = suspect});
        } else {
            known->suspect = suspect;
        }
    }
    return result;
}

std::vector<CrashDecision> PluginManager::decide(
    const std::vector<CrashSuspect>& suspects) const
{
    if (m_crashRecovery.decide) {
        try {
            return m_crashRecovery.decide(suspects);
        }
        catch (const std::exception& e) {
            m_logger->error(
                "The crash recovery handler failed, using the default "
                "decisions: {}",
                e.what());
        }
        catch (...) {
            m_logger->error(
                "The crash recovery handler failed, using the default "
                "decisions");
        }
    }
    std::vector<CrashDecision> result;
    std::ranges::transform(suspects, std::back_inserter(result),
                           defaultDecision);
    return result;
}

void PluginManager::apply(CrashDecision decision, Entry& entry)
{
    auto& record = entry.record;
    switch (decision) {
    case CrashDecision::Disable:
        record.enabled       = false;
        entry.enabledAtStart = false;
        m_choices.save(record.descriptor.id(), false);
        m_logger->info("Disabled plugin {} after the crash", idOf(record));
        emit pluginStateChanged(record.descriptor.id());
        return;
    case CrashDecision::SkipThisTime:
        entry.skippedAfterCrash = true;
        m_logger->info("Skipping plugin {} in this session after the crash",
                       idOf(record));
        return;
    case CrashDecision::KeepEnabled:
        m_logger->info("Keeping plugin {} enabled after the crash",
                       idOf(record));
        return;
    }
}

std::optional<CrashMarkers::Scope> PluginManager::mark(
    const PluginRecord& record, PluginEntryPoint entryPoint) const
{
    if (m_crashRecovery.markers == nullptr) { return std::nullopt; }
    return m_crashRecovery.markers->enter(record.descriptor, entryPoint);
}

void PluginManager::stopPlugins()
{
    // stop() takes the plugin out of the run order. No copy of it: the
    // destructor calls this, and copying could throw.
    while (!m_runOrder.empty()) {
        stop(*m_runOrder.back());
    }
}

std::vector<PluginRecord> PluginManager::unexpectedlyNotRunning() const
{
    std::vector<PluginRecord> result;
    for (const auto& entry : m_entries) {
        const auto& record = entry.record;
        if (record.state == PluginState::NotRunning &&
            (record.enabled || record.required) && !record.reason.isEmpty() &&
            !entry.blockedByUserChoice) {
            result.push_back(record);
        }
    }
    return result;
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
    const auto* found = find(id);
    if (found == nullptr) { return std::nullopt; }
    return found->record;
}

void PluginManager::start(Entry& entry, DependencyIds dependencies)
{
    // What the plugin adds, or what is removed after it failed, is applied
    // once.
    const AppearanceBatch appearance{m_contextResources.appearanceManager};
    QElapsedTimer timer;
    timer.start();
    entry.dependencies  = dependencies;
    const auto failure  = tryStart(entry, std::move(dependencies));
    const auto duration = timer.elapsed();

    if (failure) {
        {
            // Destroying the plugin object runs its code.
            const auto marker = mark(entry.record, PluginEntryPoint::Start);
            destroy(entry);
        }
        entry.record.state  = PluginState::Failed;
        entry.record.reason = *failure;
        m_logger->error("Plugin {} failed to start after {} ms: {}",
                        idOf(entry.record), duration, failure->toStdString());
    } else {
        entry.record.state = PluginState::Running;
        entry.record.reason.clear();
        m_runOrder.push_back(&entry);
        m_logger->info("Started plugin {} in {} ms", idOf(entry.record),
                       duration);
    }
    emit pluginStateChanged(entry.record.descriptor.id());
}

std::optional<QString> PluginManager::tryStart(Entry& entry,
                                               DependencyIds dependencies)
{
    entry.context = std::make_unique<ManagedPluginContext>(
        entry.record.descriptor, m_contextResources, ++m_lastStartNumber,
        std::move(dependencies), m_logger,
        m_rules.centralWidgetPlugin == entry.record.descriptor.id());

    return callPlugin([&]() -> std::optional<QString> {
        auto loaded = [&] {
            const auto marker = mark(entry.record, PluginEntryPoint::Load);
            return m_loader.load(entry.record.libraryPath);
        }();
        if (loaded.plugin == nullptr) { return loaded.error; }

        // Before start(), so that destroy() destroys it if that fails.
        entry.plugin = std::move(loaded.plugin);
        if (m_contextResources.installTranslations) {
            m_contextResources.installTranslations(
                entry.record.descriptor.id());
            entry.hasTranslations = true;
        }
        const auto marker = mark(entry.record, PluginEntryPoint::Start);
        const auto result = entry.plugin->start(*entry.context);
        entry.context->endStart();
        if (!result.succeeded()) { return result.reason(); }
        return std::nullopt;
    });
}

void PluginManager::destroy(Entry& entry) const
{
    entry.context->removeContributions();
    entry.plugin.reset();
    entry.context.reset();
    entry.dependencies.clear();
    // Last: the plugin's destructor may still translate.
    if (std::exchange(entry.hasTranslations, false) &&
        m_contextResources.removeTranslations) {
        // Mustn't throw: the manager's destructor gets here.
        try {
            m_contextResources.removeTranslations(entry.record.descriptor.id());
        }
        catch (const std::exception& e) {
            m_logger->error("Couldn't remove the translations of plugin {}: {}",
                            idOf(entry.record), e.what());
        }
        catch (...) {
            m_logger->error("Couldn't remove the translations of plugin {}",
                            idOf(entry.record));
        }
    }
}

void PluginManager::stop(Entry& entry)
{
    // First, so that a stop() that runs an event loop isn't stopped again.
    entry.record.state = PluginState::NotRunning;
    std::erase(m_runOrder, &entry);

    QElapsedTimer timer;
    timer.start();
    auto marker         = mark(entry.record, PluginEntryPoint::Stop);
    const auto failure  = callPlugin([&]() -> std::optional<QString> {
        entry.plugin->stop();
        return std::nullopt;
    });
    const auto duration = timer.elapsed();
    destroy(entry);
    marker.reset();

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

void PluginManager::startStartable(const std::set<std::size_t>* only)
{
    failCycles();
    for (auto* entry : startOrder()) {
        const auto index = static_cast<std::size_t>(entry - m_entries.data());
        if (!isStartable(entry->record) ||
            (only != nullptr && !only->contains(index))) {
            continue;
        }
        if (entry->skippedAfterCrash) {
            block(*entry,
                  {.reason = QCoreApplication::translate(
                       "aide::core::PluginManager", "Skipped after a crash"),
                   .logText      = QStringLiteral("skipped after a crash"),
                   .byUserChoice = true});
        } else if (const auto why = whyBlocked(*entry)) {
            block(*entry, *why);
        } else {
            start(*entry, usedDependencies(*entry));
        }
    }
}

namespace
{
    // What the page and the signal care about.
    struct Snapshot
    {
        PluginState state{PluginState::NotRunning};
        QString reason;
        bool enabled{false};
        bool restartRequired{false};

        bool operator==(const Snapshot&) const = default;
    };

    Snapshot snapshotOf(const PluginRecord& record)
    {
        return {.state           = record.state,
                .reason          = record.reason,
                .enabled         = record.enabled,
                .restartRequired = record.restartRequired};
    }
} // namespace

aide::core::AppliedChoices PluginManager::applyChoices(
    const PendingChoices& choices)
{
    std::vector<Snapshot> before;
    before.reserve(m_entries.size());
    for (const auto& entry : m_entries) {
        before.push_back(snapshotOf(entry.record));
    }

    std::set<std::size_t> changed;
    for (const auto& [id, enabled] : choices) {
        const auto index = indexOf(id);
        if (!index) { continue; }
        auto& record = m_entries[*index].record;
        if (record.required || record.enabled == enabled) { continue; }
        record.enabled = enabled;
        m_choices.save(id, enabled);
        changed.insert(*index);
        // Changing the choice ends the skipping.
        m_entries[*index].skippedAfterCrash = false;
        m_logger->info("The user {} plugin {}",
                       enabled ? "enabled" : "disabled", idOf(record));
    }

    AppliedChoices result;
    if (!changed.empty() && m_crashRecovery.startWithoutPlugins) {
        markChangedChoices();
    } else if (!changed.empty() && m_startRequested) {
        std::set<std::size_t> retry;
        for (const auto index : changed) {
            if (m_entries[index].record.state == PluginState::Failed) {
                retry.insert(index);
            }
        }
        const auto plan       = planChanges(wouldRun(retry), changed);
        result.restartReasons = objectionsTo(plan);
        if (result.restartReasons.isEmpty()) {
            result.startFailures = carryOut(plan, changed);
        } else {
            m_logger->info(
                "The changed plugin choices take effect after a restart: {}",
                result.restartReasons.join(QStringLiteral("; ")).toStdString());
        }
        updateRestartMarkers();
    }

    for (std::size_t i = 0; i < m_entries.size(); ++i) {
        if (snapshotOf(m_entries[i].record) != before[i]) {
            emit pluginStateChanged(m_entries[i].record.descriptor.id());
        }
    }
    return result;
}

std::vector<bool> PluginManager::wouldRun(
    const std::set<std::size_t>& retry) const
{
    std::vector<bool> runs(m_entries.size(), false);
    for (std::size_t i = 0; i < m_entries.size(); ++i) {
        const auto& record = m_entries[i].record;
        const bool usable =
            !record.libraryPath.isEmpty() && !m_entries[i].skippedAfterCrash &&
            (record.state == PluginState::NotRunning ||
             record.state == PluginState::Running ||
             (record.state == PluginState::Failed && retry.contains(i)));
        runs[i] = usable && (record.enabled || record.required);
    }

    // A Plugin whose required dependency doesn't run doesn't either.
    bool removed = true;
    while (removed) {
        removed = false;
        for (std::size_t i = 0; i < m_entries.size(); ++i) {
            if (!runs[i]) { continue; }
            for (const auto& dependency :
                 m_entries[i].record.descriptor.dependencies()) {
                if (dependency.optional) { continue; }
                const auto found = indexOf(dependency.id);
                if (!found || !runs[*found] ||
                    !dependency.accepts(
                        m_entries[*found].record.descriptor.version())) {
                    runs[i] = false;
                    removed = true;
                    break;
                }
            }
        }
    }
    return runs;
}

aide::core::DependencyIds PluginManager::wantedDependencies(
    std::size_t index, const std::vector<bool>& runs) const
{
    DependencyIds wanted;
    for (const auto& dependency :
         m_entries[index].record.descriptor.dependencies()) {
        const auto found = indexOf(dependency.id);
        if (!dependency.optional ||
            (found && runs[*found] &&
             dependency.accepts(
                 m_entries[*found].record.descriptor.version()))) {
            wanted.insert(dependency.id.value().toStdString());
        }
    }
    return wanted;
}

std::set<std::size_t> PluginManager::withDependents(
    const std::set<std::size_t>& changed) const
{
    std::set<std::size_t> result{changed};
    std::deque<std::size_t> queue{changed.begin(), changed.end()};
    while (!queue.empty()) {
        const auto& id = m_entries[queue.front()].record.descriptor.id();
        queue.pop_front();
        for (std::size_t i = 0; i < m_entries.size(); ++i) {
            const auto& dependencies =
                m_entries[i].record.descriptor.dependencies();
            const bool depends = std::ranges::any_of(
                dependencies,
                [&id](const auto& dependency) { return dependency.id == id; });
            if (depends && result.insert(i).second) { queue.push_back(i); }
        }
    }
    return result;
}

PluginManager::ChangePlan PluginManager::planChanges(
    const std::vector<bool>& runs, const std::set<std::size_t>& changed) const
{
    ChangePlan plan{.affected = withDependents(changed),
                    .toStop   = {},
                    .toStart  = {}};
    for (const auto* entry : m_runOrder) {
        const auto index = static_cast<std::size_t>(entry - m_entries.data());
        if (!plan.affected.contains(index)) { continue; }
        if (!runs[index] ||
            entry->dependencies != wantedDependencies(index, runs)) {
            plan.toStop.insert(index);
        }
    }

    // A Plugin stops before its dependencies, so it restarts with them.
    bool added = true;
    while (added) {
        added = false;
        for (const auto* entry : m_runOrder) {
            const auto index =
                static_cast<std::size_t>(entry - m_entries.data());
            if (plan.toStop.contains(index)) { continue; }
            const bool usesStopped =
                std::ranges::any_of(entry->dependencies, [&](const auto& id) {
                    const auto found =
                        indexOf(PluginId{QString::fromStdString(id)});
                    return found && plan.toStop.contains(*found);
                });
            if (usesStopped) {
                plan.toStop.insert(index);
                added = true;
            }
        }
    }

    for (const auto i : plan.affected) {
        if (runs[i] && (m_entries[i].record.state != PluginState::Running ||
                        plan.toStop.contains(i))) {
            plan.toStart.insert(i);
        }
    }
    return plan;
}

QStringList PluginManager::objectionsTo(const ChangePlan& plan)
{
    std::set<std::size_t> affected{plan.toStop};
    affected.insert(plan.toStart.begin(), plan.toStart.end());

    QStringList reasons;
    for (const auto index : affected) {
        const auto& record = m_entries[index].record;
        if (record.descriptor.requiresRestart()) {
            reasons.append(
                QCoreApplication::translate("aide::core::PluginManager",
                                            "%1 starts and stops only with the "
                                            "application")
                    .arg(record.displayName()));
        }
    }
    for (const auto index : plan.toStop) {
        auto& entry       = m_entries[index];
        const auto reason = callPlugin([&]() -> std::optional<QString> {
            const auto marker =
                mark(entry.record, PluginEntryPoint::CannotStopQuery);
            return entry.plugin->cannotStopReason();
        });
        if (!reason) { continue; }
        m_logger->info("Plugin {} can't stop now: {}", idOf(entry.record),
                       reason->toStdString());
        reasons.append(QCoreApplication::translate("aide::core::PluginManager",
                                                   "%1 can't stop now: %2")
                           .arg(entry.record.displayName(), *reason));
    }
    return reasons;
}

std::vector<PluginRecord> PluginManager::carryOut(
    const ChangePlan& plan, const std::set<std::size_t>& changed)
{
    // Dependents first, in the exact reverse of the start order.
    std::vector<Entry*> stopping;
    for (auto* entry : std::views::reverse(m_runOrder)) {
        const auto index = static_cast<std::size_t>(entry - m_entries.data());
        if (plan.toStop.contains(index)) { stopping.push_back(entry); }
    }
    for (auto* entry : stopping) {
        stop(*entry);
    }

    for (std::size_t i = 0; i < m_entries.size(); ++i) {
        auto& entry       = m_entries[i];
        auto& record      = entry.record;
        const bool wanted = record.enabled || record.required;
        // A Failed Plugin that the user switched off or on is tried again.
        if (changed.contains(i) && record.state == PluginState::Failed) {
            record.state = PluginState::NotRunning;
            record.reason.clear();
        }
        // A disabled Plugin needs no reason not to run.
        if (record.state == PluginState::NotRunning && !wanted &&
            !record.libraryPath.isEmpty()) {
            record.reason.clear();
            entry.blockedByUserChoice = false;
        }
    }

    std::set<PluginId> wasFailed;
    for (const auto& entry : m_entries) {
        if (entry.record.state == PluginState::Failed) {
            wasFailed.insert(entry.record.descriptor.id());
        }
    }
    startStartable(&plan.affected);

    std::vector<PluginRecord> failures;
    for (const auto index : plan.toStart) {
        const auto& record = m_entries[index].record;
        if (record.state == PluginState::Failed &&
            !wasFailed.contains(record.descriptor.id())) {
            failures.push_back(record);
        }
    }
    return failures;
}

void PluginManager::markChangedChoices()
{
    for (auto& entry : m_entries) {
        entry.record.restartRequired =
            entry.record.enabled != entry.enabledAtStart;
    }
}

void PluginManager::updateRestartMarkers()
{
    const auto runs = wouldRun({});
    for (std::size_t i = 0; i < m_entries.size(); ++i) {
        auto& entry = m_entries[i];
        entry.record.restartRequired =
            entry.record.state == PluginState::Running
                ? !runs[i] || entry.dependencies != wantedDependencies(i, runs)
                : runs[i];
    }
}
