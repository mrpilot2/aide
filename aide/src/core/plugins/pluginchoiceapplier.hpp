#ifndef AIDE_PLUGIN_CHOICE_APPLIER_HPP
#define AIDE_PLUGIN_CHOICE_APPLIER_HPP

#include <map>
#include <vector>

#include <QStringList>

#include <aide/pluginid.hpp>
#include <aide/pluginrecord.hpp>

namespace aide::core
{
    /// Enabled Choices the user made on the Plugins settings page, not
    /// applied yet.
    using PendingChoices = std::map<PluginId, bool>;

    /// What became of applied Enabled Choices.
    struct AppliedChoices
    {
        /// Why the choices take effect only after a restart, for the user;
        /// empty if they took effect now.
        QStringList restartReasons;
        /// The Plugins that failed to start, with the reason.
        std::vector<PluginRecord> startFailures;
    };

    /// Applies the Enabled Choices of the Plugins settings page.
    class PluginChoiceApplier
    {
    public:
        PluginChoiceApplier()          = default;
        virtual ~PluginChoiceApplier() = default;

        PluginChoiceApplier(const PluginChoiceApplier&)            = delete;
        PluginChoiceApplier& operator=(const PluginChoiceApplier&) = delete;
        PluginChoiceApplier(PluginChoiceApplier&&)                 = delete;
        PluginChoiceApplier& operator=(PluginChoiceApplier&&)      = delete;

        /// Saves the choices and, all or nothing, starts and stops the
        /// Plugins they affect; marks them "restart required" instead if one
        /// of them requires a restart or can't stop now.
        [[nodiscard]] virtual AppliedChoices applyChoices(
            const PendingChoices& choices) = 0;
    };
} // namespace aide::core

#endif // AIDE_PLUGIN_CHOICE_APPLIER_HPP
