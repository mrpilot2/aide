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
        /// Disabled by the user or the client.
        Neutral,
        Success,
        Warning,
        Error,
    };

    /// Whether the Plugin belongs under "Needs attention": it can't run for
    /// a reason other than being disabled.
    [[nodiscard]] bool needsAttention(const PluginRecord& record);

    /// The Plugin State alone, e.g. "Running", "Disabled", "Not installed".
    [[nodiscard]] QString pluginStateText(const PluginRecord& record);

    /// The Plugin State and the reason, e.g. "Not running — Needs Charts,
    /// which is disabled".
    [[nodiscard]] QString pluginStatusText(const PluginRecord& record);

    [[nodiscard]] PluginStatusTone pluginStatusTone(const PluginRecord& record);

    /// The markers of a Plugin, e.g. "Required by the application"; @p all
    /// gives the names of the Plugins it mentions.
    [[nodiscard]] QStringList pluginTags(const PluginRecord& record,
                                         const std::vector<PluginRecord>& all);

    /// The name of the Plugin with @p id in @p all, or @p id itself.
    [[nodiscard]] QString pluginName(const PluginId& id,
                                     const std::vector<PluginRecord>& all);
} // namespace aide::core

Q_DECLARE_METATYPE(aide::core::PluginStatusTone)

#endif // AIDE_PLUGIN_STATUS_HPP
