#ifndef AIDE_PLUGIN_LOADER_HPP
#define AIDE_PLUGIN_LOADER_HPP

#include <vector>

#include <QJsonObject>
#include <QString>

#include <aide/plugininterface.hpp>

namespace aide::core
{
    /// A plugin library in an Install Location that has not been loaded.
    struct PluginLibrary
    {
        QString path;
        /// The JSON aide_add_plugin() embedded in it, see
        /// readPluginDescriptor().
        QJsonObject metadata;
    };

    struct PluginLoadResult
    {
        /// Null if the library could not be loaded.
        PluginPtr plugin;
        /// Then the system's text saying why.
        QString error;
    };

    /**
     * @brief Finds and loads plugin libraries. The seam between the plugin
     * system's rules and real libraries: QtPluginLoader in an application, an
     * in-memory fake in tests.
     */
    class PluginLoader
    {
    public:
        virtual ~PluginLoader() = default;

        /**
         * @brief The plugin libraries in the folders directly inside
         * @p installLocation, an absolute path. Runs no plugin code.
         */
        [[nodiscard]] virtual std::vector<PluginLibrary> findLibraries(
            const QString& installLocation) const = 0;

        /**
         * @brief Loads the library, unless it already is, and creates a new
         * plugin object. Lets an exception from the plugin's constructor
         * through.
         */
        [[nodiscard]] virtual PluginLoadResult load(
            const QString& libraryPath) = 0;
    };
} // namespace aide::core

#endif // AIDE_PLUGIN_LOADER_HPP
