#ifndef AIDE_PLUGIN_MANAGER_HPP
#define AIDE_PLUGIN_MANAGER_HPP

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include <QJsonObject>
#include <QString>
#include <QStringList>

#include <aide/crashsuspect.hpp>
#include <aide/loggerinterface.hpp>
#include <aide/pluginid.hpp>
#include <aide/plugininterface.hpp>
#include <aide/pluginlistinterface.hpp>
#include <aide/pluginrecord.hpp>
#include <aide/pluginrules.hpp>
#include <aide/pluginsdkinfo.hpp>

#include "crashmarkers.hpp"
#include "enabledchoices.hpp"
#include "managedplugincontext.hpp"
#include "pluginchoiceapplier.hpp"
#include "serviceregistry.hpp"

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

    /// How the PluginManager handles crashes in Plugins' code.
    struct CrashRecovery
    {
        /// Where the calls into Plugins' code are marked; nothing is marked
        /// or recovered if null.
        CrashMarkers* markers{nullptr};
        /// Decides about the Crash Suspects; without it, each one gets the
        /// default decision.
        CrashRecoveryHandler decide;
        /// Start Without Plugins.
        bool startWithoutPlugins{false};
    };

    /**
     * @brief Finds the Plugins in the Install Locations when it is created,
     * and starts and stops them. Used on the GUI thread only.
     */
    class PluginManager
        : public PluginListInterface
        , public PluginChoiceApplier
    {
    public:
        /// Finds the Plugins, without running their code.
        /// @param installLocations absolute paths.
        /// @param application what the Plugins must have been built for;
        /// without Plugin SDK info they are all Incompatible.
        /// @param contextResources what the Plugin Contexts give access to.
        /// @param crashRecovery must outlive the manager.
        PluginManager(PluginLoader& loader, const QStringList& installLocations,
                      RunningApplication application, PluginRules rules,
                      EnabledChoices choices,
                      PluginContextResources contextResources, LoggerPtr logger,
                      CrashRecovery crashRecovery = {});

        /// Stops the Plugins that are still running, without signalling it.
        ~PluginManager() override;

        PluginManager(const PluginManager&)            = delete;
        PluginManager& operator=(const PluginManager&) = delete;
        PluginManager(PluginManager&&)                 = delete;
        PluginManager& operator=(PluginManager&&)      = delete;

        /// Loads and starts every Plugin that is NotRunning and enabled or
        /// required, and whose required dependencies run, in dependency order
        /// with ties broken by Plugin ID. Makes the members of dependency
        /// cycles Failed. Only the first call does.
        ///
        /// Before that, it decides about the Crash Suspects that stale crash
        /// markers name. With Start Without Plugins, it starts none and
        /// deletes the stale markers.
        /// @return the Required Plugins that aren't running now.
        [[nodiscard]] std::vector<PluginRecord> startPlugins();

        /// Whether startPlugins() has been called, also while it runs.
        [[nodiscard]] bool wasStartRequested() const;

        /// Stops the running Plugins in the exact reverse of their start order.
        void stopPlugins();

        /// The Plugins that should run but don't, for a reason the user
        /// didn't choose: missing Required Plugins and Plugins whose required
        /// dependencies are missing, invalid, incompatible, the wrong version
        /// or failed.
        [[nodiscard]] std::vector<PluginRecord> unexpectedlyNotRunning() const;

        [[nodiscard]] std::vector<PluginRecord> plugins() const override;

        /// Saves the choices; ignores those of Required Plugins and unknown
        /// Plugin IDs. Before startPlugins(), that is all. Afterwards the
        /// affected Plugins stop and start, dependents first, unless one of
        /// them requires a restart or can't stop now: then none does, and
        /// they are marked "restart required" until a restart or until the
        /// choices are switched back. Restarts running Plugins whose
        /// Optional Dependencies start or stop.
        [[nodiscard]] AppliedChoices applyChoices(
            const PendingChoices& choices) override;

        [[nodiscard]] std::optional<PluginRecord> plugin(
            const PluginId& id) const override;

        /// Why a Plugin's required dependencies keep it from running.
        struct Blocker
        {
            /// For the user.
            QString reason;
            QString logText;
            /// Whether the user disabled the dependency that doesn't run, or
            /// one that it needs.
            bool byUserChoice{false};
        };

    private:
        struct Entry
        {
            PluginRecord record;
            // Before the plugin, which may use it until it is destroyed.
            std::unique_ptr<ManagedPluginContext> context;
            PluginPtr plugin;
            // Whether it doesn't run only because the user disabled one of
            // its dependencies.
            bool blockedByUserChoice{false};
            // The dependencies it started with, while it runs.
            // Initialized, so that designated initializers may leave it out.
            // NOLINTNEXTLINE(readability-redundant-member-init)
            DependencyIds dependencies{};
            // Whether the user chose to skip it in this session after it
            // crashed the application.
            bool skippedAfterCrash{false};
            // Its Enabled Choice when the session started.
            bool enabledAtStart{true};
            // Whether its translations are installed.
            bool hasTranslations{false};
        };

        /// What applying Enabled Choices changes now, by index of the
        /// entries.
        struct ChangePlan
        {
            /// The Plugins whose choice changed and their dependents, direct
            /// or not; the plan leaves all others as they are, also those
            /// that wait for a restart.
            std::set<std::size_t> affected;
            std::set<std::size_t> toStop;
            std::set<std::size_t> toStart;
        };

        /// Which Plugins would run with the current Enabled Choices, by
        /// index; the Failed ones in @p retry would run again.
        [[nodiscard]] std::vector<bool> wouldRun(
            const std::set<std::size_t>& retry) const;

        /// The dependencies the Plugin with the index would start with if
        /// those in @p runs ran.
        [[nodiscard]] DependencyIds wantedDependencies(
            std::size_t index, const std::vector<bool>& runs) const;

        /// The running Plugins that must stop, and the Plugins that must
        /// start, so that those in @p runs run, among the Plugins in
        /// @p changed and their dependents.
        [[nodiscard]] ChangePlan planChanges(
            const std::vector<bool>& runs,
            const std::set<std::size_t>& changed) const;

        /// @p changed and the Plugins that depend on them, directly or not,
        /// optionally or not.
        [[nodiscard]] std::set<std::size_t> withDependents(
            const std::set<std::size_t>& changed) const;

        /// Why the plan can't be carried out before a restart.
        [[nodiscard]] QStringList objectionsTo(const ChangePlan& plan);

        /// Stops and starts what the plan says.
        /// @param changed the Plugins whose Enabled Choice changed.
        /// @return the Plugins that failed to start.
        [[nodiscard]] std::vector<PluginRecord> carryOut(
            const ChangePlan& plan, const std::set<std::size_t>& changed);

        /// Marks the Plugins that run but shouldn't, or the other way round,
        /// or with other dependencies than they would get now.
        void updateRestartMarkers();

        /// Start Without Plugins: nothing runs before the next start, so
        /// marks the Plugins whose Enabled Choice changed since the start.
        void markChangedChoices();

        /// Starts the startable Plugins in dependency order, or gives them
        /// the reason why they don't run, after failing dependency cycles.
        /// @param only if given, the indexes of the Plugins to consider.
        void startStartable(const std::set<std::size_t>* only = nullptr);

        [[nodiscard]] std::optional<std::size_t> indexOf(
            const PluginId& id) const;
        [[nodiscard]] Entry* find(const PluginId& id);
        [[nodiscard]] const Entry* find(const PluginId& id) const;

        /// Makes the required dependencies of the Required Plugins required
        /// too, transitively.
        void requireDependenciesOfRequiredPlugins();

        /// The indexes of the startable Plugins (usable, and enabled or
        /// required) among the dependencies of the startable Plugin with the
        /// index; none if it isn't startable. Only they form dependency cycles
        /// and the start order.
        [[nodiscard]] std::vector<std::size_t> startableDependencies(
            std::size_t index) const;

        /// A dependency cycle from the Plugin with the index back to it; empty
        /// if there is none.
        [[nodiscard]] std::vector<std::size_t> cycleThrough(
            std::size_t start) const;

        /// Makes the members of dependency cycles Failed.
        void failCycles();

        /// The Plugins in dependency order, with ties broken by Plugin ID.
        [[nodiscard]] std::vector<Entry*> startOrder();

        [[nodiscard]] std::optional<Blocker> whyBlocked(
            const Entry& entry) const;

        /// The Plugin IDs of the running dependencies in their version range,
        /// logging those that aren't.
        [[nodiscard]] DependencyIds usedDependencies(const Entry& entry) const;

        /// Gives the Plugin the reason why it doesn't run, and logs it.
        void block(Entry& entry, const Blocker& blocker) const;

        void logRequiredNotRunning() const;

        /// Decides about the Crash Suspects that stale markers name.
        void recoverFromCrash();

        /// A Crash Suspect with the index of its entry.
        struct FoundSuspect
        {
            std::size_t index{0};
            CrashSuspect suspect;
        };

        /// The suspects that the stale markers name.
        [[nodiscard]] std::vector<FoundSuspect> crashSuspects(
            const std::vector<CrashMarker>& markers) const;

        /// What the client's handler decides, or else the default.
        [[nodiscard]] std::vector<CrashDecision> decide(
            const std::vector<CrashSuspect>& suspects) const;

        void apply(CrashDecision decision, Entry& entry);

        /// Start Without Plugins: deletes the stale markers and gives the
        /// Required Plugins the reason why they don't run.
        void startNoPlugin();

        /// Marks the call into the Plugin's code, if there are markers.
        [[nodiscard]] std::optional<CrashMarkers::Scope> mark(
            const PluginRecord& record, PluginEntryPoint entryPoint) const;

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

        void start(Entry& entry, DependencyIds dependencies);

        void stop(Entry& entry);

        /// Removes what the plugin added, then destroys the plugin object if
        /// there is one, then removes its translations.
        void destroy(Entry& entry) const;

        /// Loads and starts the plugin; the reason if that failed.
        [[nodiscard]] std::optional<QString> tryStart(
            Entry& entry, DependencyIds dependencies);

        PluginLoader& m_loader;
        RunningApplication m_application;
        // The application's build values with what its Plugin SDK declares.
        QJsonObject m_requiredValues;
        PluginRules m_rules;
        EnabledChoices m_choices;
        PluginContextResources m_contextResources;
        LoggerPtr m_logger;
        CrashRecovery m_crashRecovery;
        // By Plugin ID; not added to or removed from after the constructor.
        std::vector<Entry> m_entries;
        // The running Plugins, in the order they started.
        std::vector<Entry*> m_runOrder;
        bool m_startRequested{false};
        // The number of the last start of a plugin, the precedence of its
        // Close Checks: a later start's run first.
        std::uint64_t m_lastStartNumber{0};
    };
} // namespace aide::core

#endif // AIDE_PLUGIN_MANAGER_HPP
