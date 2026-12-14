#ifndef AIDE_NOTIFICATIONS_TOOL_WINDOW_HPP
#define AIDE_NOTIFICATIONS_TOOL_WINDOW_HPP

#include <aide/builtintoolwindows.hpp>
#include <aide/notificationmanagerinterface.hpp>
#include <aide/settingsinterface.hpp>
#include <aide/toolwindowmanagerinterface.hpp>

namespace aide::gui
{
    class MainWindow;

    /**
     * @brief Registers the built-in Notifications Tool Window with
     * @p toolWindows; see Application::enableNotificationsToolWindow().
     *
     * Its content is the main window's Notification view, whose settings
     * action is added to the options menu. If that view was handed to the
     * Tool Window before (it was then destroyed when the Tool Window was
     * unregistered), the main window creates a new one.
     */
    bool enableNotificationsToolWindow(
        ToolWindowManagerInterface& toolWindows, MainWindow& mainWindow,
        NotificationManagerInterface& notifications,
        SettingsInterface& settings, const BuiltInToolWindowOptions& options);
} // namespace aide::gui

#endif // AIDE_NOTIFICATIONS_TOOL_WINDOW_HPP
