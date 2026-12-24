#include "pluginmanager.hpp"

#include <algorithm>
#include <concepts>
#include <exception>
#include <iterator>
#include <ranges>
#include <string>
#include <utility>

#include <QCoreApplication>
#include <QElapsedTimer>

#include <type_traits>

#include "buildvalues.hpp"
#include "plugindescriptorreader.hpp"
#include "pluginloader.hpp"

using aide::PluginDescriptor;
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
                             RunningApplication application, LoggerPtr logger)
    : m_loader{loader}
    , m_application{std::move(application)}
    , m_logger{std::move(logger)}
{
    addPluginSdk(m_application.buildValues, m_application.sdk);
    if (m_application.sdk.applicationId.isEmpty()) {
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

void PluginManager::findPlugins(const QString& installLocation)
{
    m_logger->debug("Looking for plugins in {}", installLocation.toStdString());
    for (const auto& library : m_loader.findLibraries(installLocation)) {
        auto [descriptor, error] = readPluginDescriptor(library.metadata);
        if (!descriptor) {
            m_logger->error("Ignoring the plugin library {}: {}",
                            library.path.toStdString(), error.toStdString());
            continue;
        }
        m_logger->info("Found plugin {} {} in {}",
                       descriptor->id().value().toStdString(),
                       descriptor->version().toString().toStdString(),
                       library.path.toStdString());
        PluginRecord record{.descriptor = *descriptor,
                            .state      = PluginState::NotRunning,
                            .reason     = {},
                            .details    = {}};
        markIfIncompatible(record, library.metadata);
        m_entries.push_back({.libraryPath = library.path,
                             .record      = std::move(record),
                             .context     = nullptr,
                             .plugin      = nullptr});
    }
}

void PluginManager::markIfIncompatible(PluginRecord& record,
                                       const QJsonObject& metadata) const
{
    if (m_application.sdk.applicationId.isEmpty()) {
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

    const auto mismatches =
        compareBuildValues(m_application.buildValues, found);
    if (mismatches.empty()) { return; }

    record.state  = PluginState::Incompatible;
    record.reason = plainReason(mismatches, m_application.displayName);
    const bool otherApplication =
        mismatches.front().kind == BuildValueKind::ApplicationId;
    QStringList logged;
    for (const auto& mismatch : mismatches) {
        logged.append(logText(mismatch));
        // Another application's Plugin API Version says nothing about this one.
        if (otherApplication &&
            mismatch.kind == BuildValueKind::PluginApiVersion) {
            continue;
        }
        const auto text = describe(mismatch, m_application.displayName);
        if (text != record.reason) { record.details.append(text); }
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
        auto loaded = m_loader.load(entry.libraryPath);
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
