#ifndef AIDE_PLUGIN_RULES_HPP
#define AIDE_PLUGIN_RULES_HPP

#include <functional>
#include <optional>
#include <set>

#include <QString>

#include <aide/plugindescriptor.hpp>
#include <aide/pluginid.hpp>

namespace aide
{
    /**
     * @brief Decides whether a Plugin may run: nothing if it may, otherwise
     * the reason why not, for the user.
     */
    using PluginFilter =
        std::function<std::optional<QString>(const PluginDescriptor&)>;

    /**
     * @brief Which Plugins the client application wants to run.
     *
     * Filled through ApplicationConfig::requirePlugin(),
     * setCentralWidgetPlugin(), setPluginDisabledByDefault() and
     * setPluginFilter().
     */
    struct PluginRules
    {
        /// The Required Plugins.
        std::set<PluginId> required;
        /// The Plugin that may set the central widget, a Required Plugin too
        /// even if it isn't in required; nothing if the client named none.
        std::optional<PluginId> centralWidgetPlugin;
        /// The Plugins that don't run before the user enables them.
        std::set<PluginId> disabledByDefault;
        /// Empty if the client set none.
        PluginFilter filter;
    };
} // namespace aide

#endif // AIDE_PLUGIN_RULES_HPP
