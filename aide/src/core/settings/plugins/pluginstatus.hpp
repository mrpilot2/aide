#ifndef AIDE_PLUGIN_STATUS_HPP
#define AIDE_PLUGIN_STATUS_HPP

#include <cstdint>
#include <vector>

#include <QMetaType>
#include <QString>
#include <QStringList>

#include <aide/pluginrecord.hpp>

namespace aide::core
{
    /// How the Plugins settings page colours a Plugin's status.
    enum class PluginStatusTone : std::uint8_t
    {
        /// Nothing is wrong, but it doesn't run, e.g. because it is
        /// disabled.
        Neutral,
        Success,
        Warning,
        Error,
    };

    /// Whether the Plugin belongs under "Needs attention": it can't run for
    /// a reason other than being disabled or not started yet.
    [[nodiscard]] bool needsAttention(const PluginRecord& record);

    /// The status without its reason, e.g. "Running", "Disabled" or "Not
    /// installed"; finer than the Plugin State.
    [[nodiscard]] QString pluginStateText(const PluginRecord& record);

    /// The status and its reason, e.g. "Not running — Needs Charts,
    /// which is disabled".
    [[nodiscard]] QString pluginStatusText(const PluginRecord& record);

    [[nodiscard]] PluginStatusTone pluginStatusTone(const PluginRecord& record);

    /// The markers of a Plugin, e.g. "Required by the application" or
    /// "restart required"; @p all gives the names of the Plugins it
    /// mentions.
    [[nodiscard]] QStringList pluginTags(const PluginRecord& record,
                                         const std::vector<PluginRecord>& all);

    /// "changed, not applied", for a Plugin whose Enabled Choice the user
    /// changed on the Plugins settings page without applying it.
    [[nodiscard]] QString pluginChangedTag();

    /// "Not installed", for a Plugin that wasn't found.
    [[nodiscard]] QString pluginNotInstalledText();

    /// The name of the Plugin with @p id in @p all, or @p id itself.
    [[nodiscard]] QString pluginName(const PluginId& id,
                                     const std::vector<PluginRecord>& all);
} // namespace aide::core

Q_DECLARE_METATYPE(aide::core::PluginStatusTone)

#endif // AIDE_PLUGIN_STATUS_HPP
