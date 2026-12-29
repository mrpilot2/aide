#ifndef AIDE_PLUGIN_CHOICES_HPP
#define AIDE_PLUGIN_CHOICES_HPP

#include <vector>

#include <aide/pluginid.hpp>
#include <aide/pluginrecord.hpp>

#include "plugins/pluginchoiceapplier.hpp"

namespace aide::core
{
    /// What else changes with one Enabled Choice.
    struct PluginChoiceCascade
    {
        /// The Plugins whose Enabled Choice changes, the chosen one first.
        std::vector<PluginId> changed;
        /// Disabling: the running Plugins that stop too, because they need
        /// the chosen one, directly or through others. They keep their
        /// choices.
        std::vector<PluginId> stopped;
        /// Enabling: the required dependencies, direct or not, that can't
        /// run whatever the user chooses: missing, invalid, incompatible,
        /// failed or of the wrong version.
        std::vector<PluginId> cannotRun;
    };

    /// The choice @p pending holds for @p record, or else its Enabled
    /// Choice; true for a Required Plugin.
    [[nodiscard]] bool pendingOrEnabled(const PluginRecord& record,
                                        const PendingChoices& pending);

    /// What disabling the Plugin @p id of @p all stops too.
    [[nodiscard]] PluginChoiceCascade disablingCascade(
        const PluginId& id, const std::vector<PluginRecord>& all);

    /// What enabling the Plugin @p id of @p all enables too: its disabled
    /// required dependencies, direct or not, as @p pending leaves them.
    [[nodiscard]] PluginChoiceCascade enablingCascade(
        const PluginId& id, const std::vector<PluginRecord>& all,
        const PendingChoices& pending);
} // namespace aide::core

#endif // AIDE_PLUGIN_CHOICES_HPP
