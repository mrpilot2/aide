#include "pluginmanager.hpp"

#include <algorithm>
#include <concepts>
#include <exception>
#include <iterator>
#include <ranges>
#include <string>
#include <utility>

#include <QElapsedTimer>

#include <type_traits>

#include "plugindescriptorreader.hpp"
#include "pluginloader.hpp"

using aide::PluginDescriptor;
using aide::core::PluginManager;
using aide::core::PluginStatus;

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

    std::string idOf(const PluginStatus& status)
    {
        return status.descriptor.id().value().toStdString();
    }
} // namespace

PluginManager::PluginManager(PluginLoader& loader,
                             const QStringList& installLocations,
                             LoggerPtr logger)
    : m_loader{loader}
    , m_logger{std::move(logger)}
{
    for (const auto& location : installLocations) {
        findPlugins(location);
    }
    std::ranges::stable_sort(m_entries, {}, [](const Entry& entry) {
        return entry.status.descriptor.id();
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
        m_entries.push_back({.libraryPath = library.path,
                             .status      = {.descriptor = *descriptor,
                                             .state      = PluginState::NotRunning,
                                             .reason     = {}},
                             .context     = nullptr,
                             .plugin      = nullptr});
    }
}

void PluginManager::startPlugins()
{
    for (auto& entry : m_entries) {
        if (entry.status.state == PluginState::NotRunning) { start(entry); }
    }
}

void PluginManager::stopPlugins()
{
    for (auto& entry : std::views::reverse(m_entries)) {
        if (entry.status.state == PluginState::Running) { stop(entry); }
    }
}

std::vector<PluginStatus> PluginManager::plugins() const
{
    std::vector<PluginStatus> result;
    result.reserve(m_entries.size());
    std::ranges::transform(m_entries, std::back_inserter(result),
                           &Entry::status);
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
        entry.status.state  = PluginState::Failed;
        entry.status.reason = *failure;
        m_logger->error("Plugin {} failed to start after {} ms: {}",
                        idOf(entry.status), duration, failure->toStdString());
        return;
    }
    entry.status.state = PluginState::Running;
    m_logger->info("Started plugin {} in {} ms", idOf(entry.status), duration);
}

std::optional<QString> PluginManager::tryStart(Entry& entry)
{
    entry.context = std::make_unique<Context>(entry.status.descriptor);

    return callPlugin([&]() -> std::optional<QString> {
        auto loaded = m_loader.load(entry.libraryPath);
        if (loaded.plugin == nullptr) { return loaded.error; }

        const auto result = loaded.plugin->start(*entry.context);
        if (!result.succeeded()) { return result.reason(); }

        entry.plugin = std::move(loaded.plugin);
        return std::nullopt;
    });
}

void PluginManager::stop(Entry& entry)
{
    // First, so that a stop() that runs an event loop isn't stopped again.
    entry.status.state = PluginState::NotRunning;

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
        entry.status.state  = PluginState::Failed;
        entry.status.reason = *failure;
        m_logger->error("Plugin {} failed to stop after {} ms: {}",
                        idOf(entry.status), duration, failure->toStdString());
        return;
    }
    m_logger->info("Stopped plugin {} in {} ms", idOf(entry.status), duration);
}
