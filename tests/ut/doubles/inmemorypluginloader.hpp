#ifndef AIDE_IN_MEMORY_PLUGIN_LOADER_HPP
#define AIDE_IN_MEMORY_PLUGIN_LOADER_HPP

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include <QJsonObject>
#include <QString>

#include <aide/plugininterface.hpp>

#include "plugins/pluginloader.hpp"

namespace aide::test
{
    /// A plugin of the InMemoryPluginLoader. Every hook may throw.
    struct InMemoryPlugin
    {
        std::function<void()> onConstruct;
        std::function<PluginStartResult(PluginContext&)> onStart;
        std::function<void()> onStop;
        /// Set to make loading the library fail with this text.
        QString loadError;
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

        /// What an aIDE that runs the plugins added without other build values
        /// was built with.
        [[nodiscard]] static QJsonObject aideBuildValues();

        /// The same with the application "com.example.myapplication" and its
        /// Plugin API Version 4, as in a plugin's metadata.
        [[nodiscard]] static QJsonObject buildValues();

        /// Adds a plugin library with the given embedded metadata.
        void addLibrary(const QString& installLocation, const QString& id,
                        const QJsonObject& metadata,
                        InMemoryPlugin plugin = {});

        /// "load <id>", "start <id>", "stop <id>" and "destroy <id>", in
        /// the order they happened.
        [[nodiscard]] const std::vector<std::string>& events() const;

        [[nodiscard]] std::vector<core::PluginLibrary> findLibraries(
            const QString& installLocation) const override;

        [[nodiscard]] core::PluginLoadResult load(
            const QString& libraryPath) override;

    private:
        struct Library
        {
            QString id;
            InMemoryPlugin plugin;
        };

        std::map<QString, std::vector<core::PluginLibrary>> m_locations;
        std::map<QString, Library> m_libraries;
        // Shared with the plugin objects, which may outlive the loader.
        std::shared_ptr<std::vector<std::string>> m_events{
            std::make_shared<std::vector<std::string>>()};
    };
} // namespace aide::test

#endif // AIDE_IN_MEMORY_PLUGIN_LOADER_HPP
