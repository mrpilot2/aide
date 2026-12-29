#ifndef AIDE_IN_MEMORY_PLUGIN_LOADER_HPP
#define AIDE_IN_MEMORY_PLUGIN_LOADER_HPP

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <QJsonObject>
#include <QString>

#include <aide/plugininterface.hpp>

#include "plugins/pluginloader.hpp"

namespace aide::test
{
    /// A plugin of the InMemoryPluginLoader. Every hook but onDestroy may
    /// throw.
    struct InMemoryPlugin
    {
        std::function<void()> onConstruct;
        std::function<PluginStartResult(PluginContext&)> onStart;
        std::function<void()> onStop;
        /// Runs in the plugin object's destructor, so it must not throw.
        std::function<void()> onDestroy;
        /// Set to make loading the library fail with this text.
        QString loadError;
        /// What cannotStopReason() returns; nothing if it isn't set.
        std::function<std::optional<QString>()> onCannotStop;
    };

    /**
     * @brief A PluginLoader without libraries: hands out the metadata and
     * plugin objects a test added, and records every call into plugin code.
     */
    class InMemoryPluginLoader : public core::PluginLoader
    {
    public:
        /// Adds a plugin with a valid descriptor: name "Name of <id>",
        /// version 1.2.3, vendor "Acme".
        void addPlugin(const QString& installLocation, const QString& id,
                       InMemoryPlugin plugin          = {},
                       const QJsonObject& builtValues = buildValues());

        /// Adds a plugin like addPlugin(), whose descriptor has @p fields
        /// too, or instead of the defaults.
        void addPluginWithFields(
            const QString& installLocation, const QString& id,
            const QJsonObject& fields, InMemoryPlugin plugin = {},
            const QJsonObject& builtValues = buildValues());

        /// What an aIDE that runs the plugins added without other build values
        /// was built with.
        [[nodiscard]] static QJsonObject aideBuildValues();

        /// The same with the application "com.example.myapplication" and its
        /// Plugin API Version 4, as in a plugin's metadata.
        [[nodiscard]] static QJsonObject buildValues();

        /// The metadata addPlugin() embeds.
        [[nodiscard]] static QJsonObject metadata(
            const QString& id, const QJsonObject& builtValues = buildValues());

        /// Adds a plugin library with the given embedded metadata.
        /// @param folder the folder in the Install Location, by default one
        /// named like the file.
        void addLibrary(const QString& installLocation, const QString& fileName,
                        const QJsonObject& metadata, InMemoryPlugin plugin = {},
                        const QString& folder = {});

        /// Puts a file next to the plugin that addPlugin() added.
        void addNeighbour(const QString& installLocation, const QString& id,
                          const QString& fileName);

        /// Adds a library that lies directly in the Install Location.
        void addMisplacedLibrary(const QString& installLocation,
                                 const QString& path);

        /// "load <id>", "start <id>", "ask <id>" (cannotStopReason()), "stop
        /// <id>" and "destroy <id>", in the order they happened.
        [[nodiscard]] const std::vector<std::string>& events() const;

        [[nodiscard]] core::InstallLocationContent findLibraries(
            const QString& installLocation) const override;

        [[nodiscard]] core::PluginLoadResult load(
            const QString& libraryPath) override;

    private:
        struct Library
        {
            QString id;
            InMemoryPlugin plugin;
        };

        std::map<QString, core::InstallLocationContent> m_locations;
        std::map<QString, Library> m_libraries;
        // Shared with the plugin objects, which may outlive the loader.
        std::shared_ptr<std::vector<std::string>> m_events{
            std::make_shared<std::vector<std::string>>()};
    };
} // namespace aide::test

#endif // AIDE_IN_MEMORY_PLUGIN_LOADER_HPP
