#ifndef AIDE_PLUGIN_LIST_INTERFACE_HPP
#define AIDE_PLUGIN_LIST_INTERFACE_HPP

#include <optional>
#include <vector>

#include <QObject>

#include <aide/aidecore_export.h>
#include <aide/pluginid.hpp>
#include <aide/pluginrecord.hpp>

namespace aide
{
    /**
     * @brief The Plugins and their Plugin States, read-only.
     *
     * Reached through Application::plugins(). GUI thread only.
     */
    class AIDECORE_EXPORT PluginListInterface : public QObject
    {
        Q_OBJECT
    public:
        PluginListInterface() = default;
        ~PluginListInterface() override;

        PluginListInterface(const PluginListInterface&)            = delete;
        PluginListInterface& operator=(const PluginListInterface&) = delete;
        PluginListInterface(PluginListInterface&&)                 = delete;
        PluginListInterface& operator=(PluginListInterface&&)      = delete;

        /// Every Plugin found in the Install Locations and the Required
        /// Plugins that are missing, sorted by Plugin ID.
        [[nodiscard]] virtual std::vector<PluginRecord> plugins() const = 0;

        /// The Plugin with this ID; the first one if several Invalid Plugins
        /// have it.
        [[nodiscard]] virtual std::optional<PluginRecord> plugin(
            const PluginId& id) const = 0;

    signals:
        /// The Plugin State of a Plugin changed. Not emitted any more when the
        /// Application is being destroyed.
        void pluginStateChanged(const aide::PluginId& id);
    };
} // namespace aide

#endif // AIDE_PLUGIN_LIST_INTERFACE_HPP
