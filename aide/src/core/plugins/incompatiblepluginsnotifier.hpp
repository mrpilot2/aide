#ifndef AIDE_INCOMPATIBLE_PLUGINS_NOTIFIER_HPP
#define AIDE_INCOMPATIBLE_PLUGINS_NOTIFIER_HPP

#include <vector>

namespace aide
{
    class NotificationManagerInterface;
    class SettingsInterface;
} // namespace aide

namespace aide::core
{
    struct PluginRecord;

    /**
     * @brief Tells the user which Plugins are Incompatible: once, and again
     * only when other Plugins are.
     */
    class IncompatiblePluginsNotifier
    {
    public:
        /// Registers the Notification Group "Plugins".
        /// @param settings remembers which Plugins the user was told about.
        IncompatiblePluginsNotifier(NotificationManagerInterface& notifications,
                                    SettingsInterface& settings);

        /// Posts one notification for all Incompatible Plugins among
        /// @p plugins, unless the last one was about the same Plugins.
        void notify(const std::vector<PluginRecord>& plugins) const;

    private:
        NotificationManagerInterface& m_notifications;
        SettingsInterface& m_settings;
    };
} // namespace aide::core

#endif // AIDE_INCOMPATIBLE_PLUGINS_NOTIFIER_HPP
