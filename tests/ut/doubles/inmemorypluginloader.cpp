#include "inmemorypluginloader.hpp"

#include <exception>
#include <utility>

using aide::PluginContext;
using aide::PluginStartResult;
using aide::core::PluginLibrary;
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
            }
            catch (...) {
                // Out of memory: the test can't go on without the event.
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
    addLibrary(installLocation, id,
               {{"descriptor", QJsonObject{{"id", id},
                                           {"name", "Name of " + id},
                                           {"version", "1.2.3"},
                                           {"vendor", "Acme"}}},
                {"buildValues", builtValues}},
               std::move(plugin));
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
                                      const QString& id,
                                      const QJsonObject& metadata,
                                      InMemoryPlugin plugin)
{
    const QString path = installLocation + "/" + id + "/" + id;
    m_locations[installLocation].push_back(
        {.path = path, .metadata = metadata});
    m_libraries[path] = {.id = id, .plugin = std::move(plugin)};
}

const std::vector<std::string>& InMemoryPluginLoader::events() const
{
    return *m_events;
}

std::vector<PluginLibrary> InMemoryPluginLoader::findLibraries(
    const QString& installLocation) const
{
    const auto it = m_locations.find(installLocation);
    return it == m_locations.end() ? std::vector<PluginLibrary>{} : it->second;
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
