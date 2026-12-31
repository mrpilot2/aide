#include "notificationstoolwindow.hpp"

#include <QCoreApplication>
#include <QIcon>
#include <QMenu>

#include <aide/gui/widgets/notificationview.hpp>
#include <aide/menucontainerinterface.hpp>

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
            .setIcon(QIcon::fromTheme(QStringLiteral("notifications")))
            .setDefaultPlace(ToolWindowAnchor::Right, ToolWindowSplit::Primary)
            .setHelpTopic(notificationsToolWindowHelpTopic()));

    return toolWindows.registerToolWindow(
        descriptor,
        [&toolWindows, &mainWindow, &notifications, &settings]() -> QWidget* {
            // Still parented to the main window: it was never handed to the
            // Tool Window, so it is the view clients already know.
            auto* view = mainWindow.notificationLogView();
            if (view == nullptr || view->parentWidget() != &mainWindow) {
                mainWindow.createNotificationLogView(notifications, settings);
                view = mainWindow.notificationLogView();
            }
            if (const auto* optionsMenu =
                    toolWindows.optionsMenu(notificationsToolWindowId());
                optionsMenu != nullptr) {
                optionsMenu->menu()->addAction(view->settingsAction());
            }
            // The main window hides the view explicitly, and a reparented
            // widget keeps that; the Tool Window shows its content with it.
            view->show();
            return view;
        });
}
