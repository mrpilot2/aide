#ifndef AIDE_PLUGIN_PROBLEMS_NOTIFIER_HPP
#define AIDE_PLUGIN_PROBLEMS_NOTIFIER_HPP

#include <vector>

#include <QString>
#include <QStringList>

#include <aide/notificationtype.hpp>

namespace aide
{
    class NotificationManagerInterface;
    class SettingsInterface;
    struct PluginRecord;
} // namespace aide

namespace aide::core
{
    /**
     * @brief Tells the user which Plugins can't run: about Incompatible ones
     * once, and again only when other Plugins are; at each start, in one
     * notification, about Failed ones and those whose dependencies can't run.
     * Names Required Plugins as such.
     */
    class PluginProblemsNotifier
    {
    public:
        /// Registers the Notification Group "Plugins".
        /// @param settings remembers which Plugins the user was told about.
        PluginProblemsNotifier(NotificationManagerInterface& notifications,
                               SettingsInterface& settings);

        /// Posts one notification for all Incompatible Plugins among
        /// @p plugins, unless the last one was about the same Plugins, and one
        /// for all Failed ones and all of @p notRunning.
        /// @param notRunning the Plugins that should run but don't, see
        /// PluginManager::unexpectedlyNotRunning().
        void notify(const std::vector<PluginRecord>& plugins,
                    const std::vector<PluginRecord>& notRunning) const;

    private:
        void notifyIncompatible(const std::vector<PluginRecord>& plugins) const;
        void notifyCantRun(const std::vector<PluginRecord>& plugins,
                           const std::vector<PluginRecord>& notRunning) const;

        /// Does nothing without lines.
        void post(NotificationType type, const QString& title,
                  const QStringList& lines) const;

        NotificationManagerInterface& m_notifications;
        SettingsInterface& m_settings;
    };
} // namespace aide::core

#endif // AIDE_PLUGIN_PROBLEMS_NOTIFIER_HPP
