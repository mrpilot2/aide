#ifndef AIDE_PLUGIN_MANAGER_HPP
#define AIDE_PLUGIN_MANAGER_HPP

#include <memory>
#include <optional>
#include <vector>

#include <QJsonObject>
#include <QString>
#include <QStringList>

#include <aide/loggerinterface.hpp>
#include <aide/plugincontext.hpp>
#include <aide/plugindescriptor.hpp>
#include <aide/plugininterface.hpp>

namespace aide::core
{
    class PluginLoader;

    /// What has become of a Plugin in the current session.
    enum class PluginState
    {
        /// Built for something else than this aIDE; never loaded.
        Incompatible,
        NotRunning,
        Running,
        Failed,
    };

    struct PluginRecord
    {
        PluginDescriptor descriptor;
        PluginState state{PluginState::NotRunning};
        /// Why the Plugin is Incompatible or Failed, for the user; empty in the
        /// other states.
        QString reason;
        /// The further reasons why it is Incompatible.
        QStringList details;
    };

    /**
     * @brief Finds the Plugins in the Install Locations when it is created,
     * and starts and stops them. Used on the GUI thread only.
     */
    class PluginManager
    {
    public:
        /// Finds the Plugins, without running their code.
        /// @param installLocations absolute paths.
        /// @param buildValues aideBuildValues(), which a Plugin must have been
        /// built with too.
        PluginManager(PluginLoader& loader, const QStringList& installLocations,
                      QJsonObject buildValues, LoggerPtr logger);

        /// Stops the Plugins that are still running.
        ~PluginManager();

        PluginManager(const PluginManager&)            = delete;
        PluginManager& operator=(const PluginManager&) = delete;
        PluginManager(PluginManager&&)                 = delete;
        PluginManager& operator=(PluginManager&&)      = delete;

        /// Loads and starts every Plugin that is NotRunning, in the order of
        /// their Plugin IDs.
        void startPlugins();

        /// Stops the running Plugins in the reverse order.
        void stopPlugins();

        /// The Plugins found, sorted by Plugin ID.
        [[nodiscard]] std::vector<PluginRecord> plugins() const;

    private:
        struct Entry
        {
            QString libraryPath;
            PluginRecord record;
            // Before the plugin, which may use it until it is destroyed.
            std::unique_ptr<PluginContext> context;
            PluginPtr plugin;
        };

        void findPlugins(const QString& installLocation);

        /// Makes the Plugin Incompatible if it was built with other values
        /// than aIDE.
        void markIfIncompatible(PluginRecord& record,
                                const QJsonObject& metadata) const;

        void start(Entry& entry);

        void stop(Entry& entry);

        /// Loads and starts the plugin; the reason if that failed.
        [[nodiscard]] std::optional<QString> tryStart(Entry& entry);

        PluginLoader& m_loader;
        QJsonObject m_buildValues;
        LoggerPtr m_logger;
        std::vector<Entry> m_entries;
    };
} // namespace aide::core

#endif // AIDE_PLUGIN_MANAGER_HPP
