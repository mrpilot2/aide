#ifndef AIDE_PLUGIN_MANAGER_HPP
#define AIDE_PLUGIN_MANAGER_HPP

#include <memory>
#include <optional>
#include <vector>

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
        NotRunning,
        Running,
        Failed,
    };

    struct PluginRecord
    {
        PluginDescriptor descriptor;
        PluginState state{PluginState::NotRunning};
        /// Why the Plugin is Failed; empty in the other states.
        QString reason;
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
        PluginManager(PluginLoader& loader, const QStringList& installLocations,
                      LoggerPtr logger);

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

        void start(Entry& entry);

        void stop(Entry& entry);

        /// Loads and starts the plugin; the reason if that failed.
        [[nodiscard]] std::optional<QString> tryStart(Entry& entry);

        PluginLoader& m_loader;
        LoggerPtr m_logger;
        std::vector<Entry> m_entries;
    };
} // namespace aide::core

#endif // AIDE_PLUGIN_MANAGER_HPP
