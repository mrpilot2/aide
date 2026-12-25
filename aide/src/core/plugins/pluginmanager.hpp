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
#include <aide/pluginsdkinfo.hpp>

namespace aide::core
{
    class PluginLoader;
    struct PluginLibrary;

    /// What has become of a Plugin in the current session.
    enum class PluginState
    {
        /// Its Plugin Descriptor is unusable, or its folder holds another
        /// plugin too; never loaded.
        Invalid,
        /// Built for something else than this application; never loaded.
        Incompatible,
        NotRunning,
        Running,
        Failed,
    };

    struct PluginRecord
    {
        QString libraryPath;
        /// If the Plugin is Invalid, required fields may be empty.
        PluginDescriptor descriptor;
        PluginState state{PluginState::NotRunning};
        /// Why the Plugin is Invalid, Incompatible or Failed, for the user;
        /// empty in the other states.
        QString reason;
        /// The further reasons why it is Invalid or Incompatible.
        QStringList details;

        /// The Plugin's name, or the file name if it has no usable one.
        [[nodiscard]] QString displayName() const;
    };

    /// What a Plugin must fit to run.
    struct RunningApplication
    {
        /// For the user.
        QString displayName;
        /// What the client declared; empty if it didn't.
        PluginSdkInfo sdk;
        /// aideBuildValues().
        QJsonObject buildValues;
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
        /// @param application what the Plugins must have been built for;
        /// without Plugin SDK info they are all Incompatible.
        PluginManager(PluginLoader& loader, const QStringList& installLocations,
                      RunningApplication application, LoggerPtr logger);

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
            PluginRecord record;
            // Before the plugin, which may use it until it is destroyed.
            std::unique_ptr<PluginContext> context;
            PluginPtr plugin;
        };

        /// Whether the client declared what Plugins must be built for.
        [[nodiscard]] bool hasPluginSdk() const;

        void findPlugins(const QString& installLocation);

        /// @param folderFiles the paths of all plugin libraries in its folder.
        void addPlugin(const PluginLibrary& library,
                       const QStringList& folderFiles);

        /// Makes the Plugin Incompatible if it was built for or with something
        /// else than the running application, or its descriptor has a newer
        /// format.
        void markIfIncompatible(PluginRecord& record,
                                const QJsonObject& metadata, int format) const;

        void compareWithApplication(PluginRecord& record,
                                    const QJsonObject& metadata) const;

        void start(Entry& entry);

        void stop(Entry& entry);

        /// Loads and starts the plugin; the reason if that failed.
        [[nodiscard]] std::optional<QString> tryStart(Entry& entry);

        PluginLoader& m_loader;
        RunningApplication m_application;
        // The application's build values with what its Plugin SDK declares.
        QJsonObject m_requiredValues;
        LoggerPtr m_logger;
        std::vector<Entry> m_entries;
    };
} // namespace aide::core

#endif // AIDE_PLUGIN_MANAGER_HPP
