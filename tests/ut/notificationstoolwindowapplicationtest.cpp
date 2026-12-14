#include <algorithm>
#include <array>
#include <functional>
#include <memory>
#include <string>

#include <catch2/catch_test_macros.hpp>

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QDialog>
#include <QIcon>
#include <QKeySequence>
#include <QLineEdit>
#include <QMenu>
#include <QPointer>
#include <QTest>
#include <QTimer>
#include <QToolButton>
#include <QTreeView>
#include <QUrl>

#include <aide/aideconstants.hpp>
#include <aide/application.hpp>
#include <aide/applicationconfig.hpp>
#include <aide/builtintoolwindows.hpp>
#include <aide/gui/widgets/notificationview.hpp>
#include <aide/helptopicid.hpp>
#include <aide/toolwindowdescriptor.hpp>
#include <aide/toolwindowmanagerinterface.hpp>

#include "mockurllauncher.hpp"

using aide::BuiltInToolWindowOptions;
using aide::HelpTopicId;
using aide::HierarchicalId;
using aide::ToolWindowAnchor;
using aide::ToolWindowSplit;
using aide::constants::CONSTANTS;
using aide::widgets::NotificationView;
using Feature = aide::ApplicationConfig::Feature;

namespace
{
    // An Application with help active through a mock launcher and Tool
    // Windows on unless the constructor is told otherwise.
    struct NotificationsApplication
    {
        static aide::ApplicationConfig prepare(
            const std::shared_ptr<aide::test::MockUrlLauncher>& launcher,
            bool toolWindows)
        {
            aide::Application::disableLoggingToConsole();
            aide::Application::setApplicationName("aide_test");
            aide::Application::setOrganizationName("aide_company");
            return aide::ApplicationConfig{}
                .setEnabled(Feature::ToolWindows, toolWindows)
                .setUrlLauncher(launcher)
                .setHelpBaseUrl(QUrl("https://x/help"));
        }

        explicit NotificationsApplication(bool toolWindows = true)
            : app{numberOfArgs, appName.data(), prepare(launcher, toolWindows)}
        {
            app.mainWindow()->setCentralWidget(central);
        }

        [[nodiscard]] aide::ToolWindowManagerInterface& manager() const
        {
            return app.toolWindowManager();
        }

        [[nodiscard]] aide::core::MainWindowInterface& mainWindow() const
        {
            return *app.mainWindow();
        }

        void showMainWindow() const
        {
            mainWindow().show();
            mainWindow().activateWindow();
            REQUIRE(QTest::qWaitForWindowActive(&mainWindow()));
        }

        // The shown Notification view, once the Tool Window shows it.
        [[nodiscard]] NotificationView* shownView() const
        {
            auto* const view = mainWindow().notificationLogView();
            REQUIRE(view != nullptr);
            REQUIRE(QTest::qWaitFor([view] { return view->isVisible(); }));
            return view;
        }

        std::shared_ptr<aide::test::MockUrlLauncher> launcher{
            std::make_shared<aide::test::MockUrlLauncher>()};
        int numberOfArgs{1};
        // NOLINTNEXTLINE
        std::array<char*, 1> appName{{const_cast<char*>("aide_test")}};
        aide::Application app;
        QLineEdit* central{new QLineEdit("central content")};
    };

    const HierarchicalId& notifications()
    {
        return aide::notificationsToolWindowId();
    }

    BuiltInToolWindowOptions visible()
    {
        return BuiltInToolWindowOptions{}.setInitiallyVisible(true);
    }

    const aide::Action* activateAction(const aide::Application& app)
    {
        const auto& actions = app.actionRegistry()->actions();
        const auto it       = actions.find(
            CONSTANTS().WINDOW_TOOL_WINDOWS.addLevel("Notifications"));
        return it == actions.end() ? nullptr : &it->second;
    }

    // Records the first popup menu @p open opens, then closes it. Works for
    // menus that block in exec() as well as for popup().
    QPointer<QMenu> openMenu(const std::function<void()>& open)
    {
        QPointer<QMenu> opened;
        QTimer timer;
        timer.setInterval(0);
        QObject::connect(&timer, &QTimer::timeout, &timer, [&] {
            auto* menu =
                qobject_cast<QMenu*>(QApplication::activePopupWidget());
            if (menu == nullptr) { return; }
            opened = menu;
            timer.stop();
            menu->close();
        });
        timer.start();
        open();
        REQUIRE(QTest::qWaitFor([&] { return !opened.isNull(); }));
        return opened;
    }

    // The menu the "⋮" button in the Tool Window's title bar opens.
    QPointer<QMenu> openOptionsMenu(const QWidget& window)
    {
        QAbstractButton* options{nullptr};
        // A new title bar shows its buttons only in the next event loop run.
        const bool shown = QTest::qWaitFor([&] {
            const auto buttons = window.findChildren<QAbstractButton*>(
                "aide_toolWindowOptions/Notifications");
            const auto it = std::ranges::find_if(
                buttons,
                [](const auto* button) { return button->isVisible(); });
            if (it != buttons.end()) { options = *it; }
            return options != nullptr;
        });
        REQUIRE(shown);
        return openMenu([options] { options->click(); });
    }

    QAction* findAction(const QList<QAction*>& actions, const QString& text)
    {
        const auto it = std::ranges::find_if(
            actions,
            [&text](const auto* action) { return action->text() == text; });
        return it == actions.end() ? nullptr : *it;
    }

    // Triggers @p action, which opens the modal settings dialog, and returns
    // the selected page's text in the dialog's page tree.
    QString settingsPageOpenedBy(QAction& action)
    {
        QString page;
        QTimer::singleShot(0, [&page] {
            auto* dialog =
                qobject_cast<QDialog*>(QApplication::activeModalWidget());
            if (dialog == nullptr) { return; }
            if (QTest::qWaitForWindowActive(dialog)) {
                for (const auto* tree : dialog->findChildren<QTreeView*>()) {
                    const auto text = tree->currentIndex().data().toString();
                    if (!text.isEmpty()) { page = text; }
                }
            }
            dialog->reject();
        });
        action.trigger();
        return page;
    }
} // namespace

TEST_CASE(
    "One call registers the Notifications Tool Window showing the "
    "notification log",
    "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const NotificationsApplication fixture;
    const QPointer<NotificationView> before{
        fixture.mainWindow().notificationLogView()};

    REQUIRE(fixture.app.enableNotificationsToolWindow(visible()));
    fixture.showMainWindow();

    REQUIRE(fixture.manager().isRegistered(notifications()));
    REQUIRE(fixture.manager().isVisible(notifications()));
    REQUIRE(fixture.shownView() == before);
}

TEST_CASE(
    "The Notifications Tool Window defaults to Right, Primary, hidden "
    "and has no shortcut",
    "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const NotificationsApplication fixture;

    REQUIRE(fixture.app.enableNotificationsToolWindow());

    REQUIRE(fixture.manager().anchor(notifications()) ==
            ToolWindowAnchor::Right);
    REQUIRE(fixture.manager().split(notifications()) ==
            ToolWindowSplit::Primary);
    REQUIRE_FALSE(fixture.manager().isVisible(notifications()));
    const auto* const action = activateAction(fixture.app);
    REQUIRE(action != nullptr);
    REQUIRE(action->description == "Notifications");
    REQUIRE(action->defaultKeySequences.isEmpty());
}

TEST_CASE(
    "The client places the Notifications Tool Window and picks its "
    "shortcut",
    "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const NotificationsApplication fixture;
    const QKeySequence alt2{Qt::ALT | Qt::Key_2};

    REQUIRE(fixture.app.enableNotificationsToolWindow(
        BuiltInToolWindowOptions{}
            .setDefaultPlace(ToolWindowAnchor::Bottom,
                             ToolWindowSplit::Secondary)
            .setInitiallyVisible(true)
            .setDefaultShortcut(alt2)));

    REQUIRE(fixture.manager().anchor(notifications()) ==
            ToolWindowAnchor::Bottom);
    REQUIRE(fixture.manager().split(notifications()) ==
            ToolWindowSplit::Secondary);
    REQUIRE(fixture.manager().isVisible(notifications()));
    const auto* const action = activateAction(fixture.app);
    REQUIRE(action != nullptr);
    REQUIRE(action->defaultKeySequences == QList<QKeySequence>{alt2});
}

TEST_CASE("The Notifications Tool Window has an icon", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const NotificationsApplication fixture;
    REQUIRE(fixture.app.enableNotificationsToolWindow());

    const auto* const button = fixture.mainWindow().findChild<QToolButton*>(
        "aide_toolWindowBarButton/Notifications");
    REQUIRE(button != nullptr);
    REQUIRE(button->icon().name() == "notifications");
    REQUIRE_FALSE(button->icon().isNull());
    REQUIRE(button->toolButtonStyle() == Qt::ToolButtonIconOnly);
}

TEST_CASE("The Notifications Tool Window is enabled only once", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const NotificationsApplication fixture;

    REQUIRE(fixture.app.enableNotificationsToolWindow());
    REQUIRE_FALSE(fixture.app.enableNotificationsToolWindow());
}

TEST_CASE("The Notifications Tool Window has only the Tool Window's title bar",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const NotificationsApplication fixture;
    REQUIRE(fixture.app.enableNotificationsToolWindow(visible()));
    fixture.showMainWindow();

    REQUIRE(fixture.shownView()->findChildren<QToolButton*>().isEmpty());
}

TEST_CASE(
    "Notification Settings in the Notifications Tool Window's options menu "
    "opens the Notifications settings page",
    "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const NotificationsApplication fixture;
    REQUIRE(fixture.app.enableNotificationsToolWindow(visible()));
    fixture.showMainWindow();
    const auto menu = openOptionsMenu(fixture.mainWindow());
    REQUIRE(menu != nullptr);
    REQUIRE(findAction(menu->actions(), "Help") != nullptr);
    auto* const settingsLink =
        findAction(menu->actions(), "Notification Settings…");
    REQUIRE(settingsLink != nullptr);

    REQUIRE(settingsPageOpenedBy(*settingsLink) == "Notifications");
}

TEST_CASE("The Notifications Tool Window declares its Help Topic",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const NotificationsApplication fixture;
    REQUIRE(fixture.app.enableNotificationsToolWindow());

    const auto topics = fixture.app.declaredHelpTopics();

    REQUIRE(
        std::ranges::find(topics, HelpTopicId{"notifications-tool-window"}) !=
        topics.end());
}

TEST_CASE(
    "Help in the Notifications Tool Window's options menu opens its "
    "Help Topic",
    "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const NotificationsApplication fixture;
    REQUIRE(fixture.app.enableNotificationsToolWindow(visible()));
    fixture.showMainWindow();

    const auto menu = openOptionsMenu(fixture.mainWindow());
    REQUIRE(menu != nullptr);
    auto* const help = findAction(menu->actions(), "Help");
    REQUIRE(help != nullptr);
    help->trigger();

    REQUIRE(fixture.launcher->lastRequestedUrl ==
            std::string("https://x/help/notifications-tool-window/"));
}

TEST_CASE("Context Help in the Notifications Tool Window opens its Help Topic",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const NotificationsApplication fixture;
    REQUIRE(fixture.app.enableNotificationsToolWindow(visible()));
    fixture.showMainWindow();
    auto* const view = fixture.shownView();
    view->setFocus();
    REQUIRE(QTest::qWaitFor([view] { return view->hasFocus(); }));

    QTest::keySequence(view, QKeySequence(QKeySequence::HelpContents));

    REQUIRE(fixture.launcher->lastRequestedUrl ==
            std::string("https://x/help/notifications-tool-window/"));
}

TEST_CASE("Without Tool Windows the Notification view accessor still works",
          "[Application]")
{
    const NotificationsApplication fixture{false};

    REQUIRE_FALSE(fixture.app.enableNotificationsToolWindow());

    auto* const view = fixture.mainWindow().notificationLogView();
    REQUIRE(view != nullptr);
    REQUIRE(view->parentWidget() == &fixture.mainWindow());
    REQUIRE_FALSE(fixture.manager().isRegistered(notifications()));
}

TEST_CASE(
    "Enabling the Notifications Tool Window again after unregistering "
    "it shows a new Notification view",
    "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const NotificationsApplication fixture;
    REQUIRE(fixture.app.enableNotificationsToolWindow(visible()));
    fixture.showMainWindow();
    const QPointer<NotificationView> first{fixture.shownView()};

    REQUIRE(fixture.manager().unregisterToolWindow(notifications()));
    REQUIRE(QTest::qWaitFor([&first] { return first.isNull(); }));
    REQUIRE(fixture.mainWindow().notificationLogView() == nullptr);

    REQUIRE(fixture.app.enableNotificationsToolWindow(visible()));
    REQUIRE(fixture.shownView() != nullptr);
}

TEST_CASE(
    "The Notifications Tool Window's options menu keeps Notification "
    "Settings when it is enabled again",
    "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const NotificationsApplication fixture;
    REQUIRE(fixture.app.enableNotificationsToolWindow(visible()));
    fixture.showMainWindow();
    REQUIRE(fixture.manager().unregisterToolWindow(notifications()));

    REQUIRE(fixture.app.enableNotificationsToolWindow(visible()));

    REQUIRE(fixture.shownView() != nullptr);
    const auto menu = openOptionsMenu(fixture.mainWindow());
    REQUIRE(menu != nullptr);
    REQUIRE(findAction(menu->actions(), "Notification Settings…") != nullptr);
}
