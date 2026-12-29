#include "inmemorypluginloader.hpp"

#include <exception>
#include <utility>

using aide::PluginContext;
using aide::PluginStartResult;
using aide::core::InstallLocationContent;
using aide::core::PluginLoadResult;
using aide::test::InMemoryPlugin;
using aide::test::InMemoryPluginLoader;

namespace
{
    using Events = std::shared_ptr<std::vector<std::string>>;

    class HookedPlugin : public aide::PluginInterface
    {
    public:
        HookedPlugin(std::string id, InMemoryPlugin hooks, Events events)
            : m_id{std::move(id)}
            , m_hooks{std::move(hooks)}
            , m_events{std::move(events)}
        {
            if (m_hooks.onConstruct) { m_hooks.onConstruct(); }
        }

        ~HookedPlugin() override
        {
            try {
                m_events->push_back("destroy " + m_id);
                if (m_hooks.onDestroy) { m_hooks.onDestroy(); }
            }
            catch (...) {
                // The test can't go on without the event or the hook.
                std::terminate();
            }
        }

        HookedPlugin(const HookedPlugin&)            = delete;
        HookedPlugin& operator=(const HookedPlugin&) = delete;
        HookedPlugin(HookedPlugin&&)                 = delete;
        HookedPlugin& operator=(HookedPlugin&&)      = delete;

        PluginStartResult start(PluginContext& context) override
        {
            m_events->push_back("start " + m_id);
            return m_hooks.onStart ? m_hooks.onStart(context)
                                   : PluginStartResult::success();
        }

        void stop() override
        {
            m_events->push_back("stop " + m_id);
            if (m_hooks.onStop) { m_hooks.onStop(); }
        }

        std::optional<QString> cannotStopReason() override
        {
            m_events->push_back("ask " + m_id);
            return m_hooks.onCannotStop ? m_hooks.onCannotStop() : std::nullopt;
        }

    private:
        std::string m_id;
        InMemoryPlugin m_hooks;
        Events m_events;
    };
} // namespace

void InMemoryPluginLoader::addPlugin(const QString& installLocation,
                                     const QString& id, InMemoryPlugin plugin,
                                     const QJsonObject& builtValues)
{
    addLibrary(installLocation, id, metadata(id, builtValues),
               std::move(plugin));
}

void InMemoryPluginLoader::addPluginWithFields(const QString& installLocation,
                                               const QString& id,
                                               const QJsonObject& fields,
                                               InMemoryPlugin plugin,
                                               const QJsonObject& builtValues)
{
    auto withFields  = metadata(id, builtValues);
    auto descriptor  = withFields["descriptor"].toObject();
    const auto names = fields.keys();
    for (const auto& name : names) {
        descriptor[name] = fields[name];
    }
    withFields["descriptor"] = descriptor;
    addLibrary(installLocation, id, withFields, std::move(plugin));
}

QJsonObject InMemoryPluginLoader::metadata(const QString& id,
                                           const QJsonObject& builtValues)
{
    return {{"format", 1},
            {"descriptor", QJsonObject{{"id", id},
                                       {"name", "Name of " + id},
                                       {"version", "1.2.3"},
                                       {"vendor", "Acme"}}},
            {"buildValues", builtValues}};
}

QJsonObject InMemoryPluginLoader::buildValues()
{
    auto values                = aideBuildValues();
    values["applicationId"]    = "com.example.myapplication";
    values["pluginApiVersion"] = "4";
    return values;
}

QJsonObject InMemoryPluginLoader::aideBuildValues()
{
    return {{"aide", "0.4.0"},          {"qt", "6.9.2"},
            {"spdlog", "1.17.0"},       {"fmt", "12.1.0"},
            {"abi", "itanium"},         {"standardLibrary", "libstdc++"},
            {"compiler", "GNU 15.2.0"}, {"aideRevision", "v0.4.0"}};
}

void InMemoryPluginLoader::addLibrary(const QString& installLocation,
                                      const QString& fileName,
                                      const QJsonObject& metadata,
                                      InMemoryPlugin plugin,
                                      const QString& folder)
{
    const QString path = installLocation + "/" +
                         (folder.isEmpty() ? fileName : folder) + "/" +
                         fileName;
    m_locations[installLocation].plugins.push_back(
        {.path = path, .metadata = metadata, .neighbours = {}});
    m_libraries[path] = {.id = fileName, .plugin = std::move(plugin)};
}

void InMemoryPluginLoader::addNeighbour(const QString& installLocation,
                                        const QString& id,
                                        const QString& fileName)
{
    const QString folder = installLocation + "/" + id + "/";
    for (auto& library : m_locations.at(installLocation).plugins) {
        if (library.path.startsWith(folder)) {
            library.neighbours.append(fileName);
        }
    }
}

void InMemoryPluginLoader::addMisplacedLibrary(const QString& installLocation,
                                               const QString& path)
{
    m_locations[installLocation].misplaced.append(path);
}

const std::vector<std::string>& InMemoryPluginLoader::events() const
{
    return *m_events;
}

InstallLocationContent InMemoryPluginLoader::findLibraries(
    const QString& installLocation) const
{
    const auto it = m_locations.find(installLocation);
    return it == m_locations.end() ? InstallLocationContent{} : it->second;
}

PluginLoadResult InMemoryPluginLoader::load(const QString& libraryPath)
{
    const auto& [id, plugin] = m_libraries.at(libraryPath);
    m_events->push_back("load " + id.toStdString());
    if (!plugin.loadError.isEmpty()) {
        return {.plugin = nullptr, .error = plugin.loadError};
    }
    return {.plugin = std::make_unique<HookedPlugin>(id.toStdString(), plugin,
                                                     m_events),
            .error  = {}};
}
