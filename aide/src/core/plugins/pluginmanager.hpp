#ifndef AIDE_PLUGIN_MANAGER_HPP
#define AIDE_PLUGIN_MANAGER_HPP

#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

#include <QJsonObject>
#include <QString>
#include <QStringList>

#include <aide/loggerinterface.hpp>
#include <aide/pluginid.hpp>
#include <aide/plugininterface.hpp>
#include <aide/pluginlistinterface.hpp>
#include <aide/pluginrecord.hpp>
#include <aide/pluginrules.hpp>
#include <aide/pluginsdkinfo.hpp>

#include "enabledchoices.hpp"
#include "managedplugincontext.hpp"

namespace aide::core
{
    class PluginLoader;
    struct InvalidReason;
    struct PluginDescriptorResult;
    struct PluginLibrary;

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
    class PluginManager : public PluginListInterface
    {
    public:
        /// Finds the Plugins, without running their code.
        /// @param installLocations absolute paths.
        /// @param application what the Plugins must have been built for;
        /// without Plugin SDK info they are all Incompatible.
        /// @param contextResources what the Plugin Contexts give access to.
        PluginManager(PluginLoader& loader, const QStringList& installLocations,
                      RunningApplication application, PluginRules rules,
                      EnabledChoices choices,
                      PluginContextResources contextResources,
                      LoggerPtr logger);

        /// Stops the Plugins that are still running, without signalling it.
        ~PluginManager() override;

        PluginManager(const PluginManager&)            = delete;
        PluginManager& operator=(const PluginManager&) = delete;
        PluginManager(PluginManager&&)                 = delete;
        PluginManager& operator=(PluginManager&&)      = delete;

        /// Loads and starts every Plugin that is NotRunning and enabled or
        /// required, in the order of their Plugin IDs. Only the first call
        /// does.
        /// @return the Required Plugins that aren't running now.
        [[nodiscard]] std::vector<PluginRecord> startPlugins();

        /// Whether startPlugins() has been called, also while it runs.
        [[nodiscard]] bool wasStartRequested() const;

        /// Stops the running Plugins in the reverse order.
        void stopPlugins();

        [[nodiscard]] std::vector<PluginRecord> plugins() const override;

        [[nodiscard]] std::optional<PluginRecord> plugin(
            const PluginId& id) const override;

    private:
        struct Entry
        {
            PluginRecord record;
            // Before the plugin, which may use it until it is destroyed.
            std::unique_ptr<ManagedPluginContext> context;
            PluginPtr plugin;
        };

        /// Whether the client declared what Plugins must be built for.
        [[nodiscard]] bool hasPluginSdk() const;

        /// Drops malformed Plugin IDs from the client's rules and logs what is
        /// wrong with the rules.
        void checkRules();

        void findPlugins(const QString& installLocation);

        void addMissingRequiredPlugins();

        [[nodiscard]] bool isRequired(const PluginId& id) const;

        /// The user's Enabled Choice, or else the client's default.
        [[nodiscard]] bool isEnabled(const PluginId& id) const;

        /// Checks the Plugin and logs what is wrong with it.
        /// @param invalidReasons why its place makes it Invalid.
        [[nodiscard]] PluginRecord createRecord(
            const PluginLibrary& library, const PluginDescriptorResult& read,
            std::vector<InvalidReason> invalidReasons) const;

        /// Adds the Plugins of one Install Location, none of which may have a
        /// usable copy in an earlier one. A usable Plugin replaces its earlier
        /// copies; one that isn't is dropped if there is an earlier copy.
        void addPlugins(std::vector<PluginRecord> found);

        void logUnusedCopy(const PluginId& id, const QString& path,
                           const QString& usedPath) const;

        /// Makes the Plugin Incompatible if it was built for or with something
        /// else than the running application, or its descriptor has a newer
        /// format.
        void markIfIncompatible(PluginRecord& record,
                                const QJsonObject& metadata, int format) const;

        void compareWithApplication(PluginRecord& record,
                                    const QJsonObject& metadata) const;

        /// Makes the Plugin Incompatible if the client's filter refuses it and
        /// it isn't required.
        void applyFilter(PluginRecord& record) const;

        void start(Entry& entry);

        void stop(Entry& entry);

        /// Removes what the plugin added, then destroys the plugin object if
        /// there is one.
        static void destroy(Entry& entry);

        /// Loads and starts the plugin; the reason if that failed.
        [[nodiscard]] std::optional<QString> tryStart(Entry& entry);

        PluginLoader& m_loader;
        RunningApplication m_application;
        // The application's build values with what its Plugin SDK declares.
        QJsonObject m_requiredValues;
        PluginRules m_rules;
        EnabledChoices m_choices;
        PluginContextResources m_contextResources;
        LoggerPtr m_logger;
        std::vector<Entry> m_entries;
        bool m_startRequested{false};
        // The number of the last start of a plugin, the precedence of its
        // Close Checks: a later start's run first.
        std::uint64_t m_lastStartNumber{0};
    };
} // namespace aide::core

#endif // AIDE_PLUGIN_MANAGER_HPP
