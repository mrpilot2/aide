#include "notificationstoolwindow.hpp"

#include <QCoreApplication>
#include <QMenu>

#include <aide/gui/widgets/notificationview.hpp>

#include "mainwindow.hpp"

bool aide::gui::enableNotificationsToolWindow(
    ToolWindowManagerInterface& toolWindows, MainWindow& mainWindow,
    NotificationManagerInterface& notifications, SettingsInterface& settings,
    const BuiltInToolWindowOptions& options)
{
    const auto descriptor = options.applyTo(
        ToolWindowDescriptor{
            notificationsToolWindowId(),
            QCoreApplication::translate("aide::gui::NotificationsToolWindow",
                                        "Notifications")}
            .setDefaultPlace(ToolWindowAnchor::Right, ToolWindowSplit::Primary)
            .setHelpTopic(notificationsToolWindowHelpTopic()));

    const auto& id = descriptor.id();
    return toolWindows.registerToolWindow(
        descriptor,
        [&toolWindows, &mainWindow, &notifications, &settings,
         id]() -> QWidget* {
            // Still parented to the main window: it was never handed to the
            // Tool Window, so it is the view clients already know.
            auto* view = mainWindow.notificationLogView();
            if (view == nullptr || view->parentWidget() != &mainWindow) {
                mainWindow.createNotificationLogView(notifications, settings);
                view = mainWindow.notificationLogView();
            }
            // The main window hides the view explicitly, and a reparented
            // widget keeps that; the Tool Window shows its content with it.
            view->show();
            // The Tool Window's title bar shows the title and the options
            // button, so the view's own header would repeat them; its
            // Notification Settings… goes into the options menu, above the
            // standard entries.
            view->setHeaderVisible(false);
            if (auto* options = toolWindows.optionsMenu(id);
                options != nullptr && options->menu() != nullptr) {
                options->menu()->addAction(view->settingsAction());
            }
            return view;
        });
}
