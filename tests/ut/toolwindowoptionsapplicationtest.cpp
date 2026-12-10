#include <algorithm>
#include <array>
#include <functional>
#include <memory>
#include <string>

#include <catch2/catch_test_macros.hpp>

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QContextMenuEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPointer>
#include <QStringList>
#include <QTest>
#include <QTimer>
#include <QUrl>

#include <aide/application.hpp>
#include <aide/applicationconfig.hpp>
#include <aide/helptopicid.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/menucontainerinterface.hpp>
#include <aide/toolwindowdescriptor.hpp>
#include <aide/toolwindowmanagerinterface.hpp>

#include "mockurllauncher.hpp"

using aide::HelpTopicId;
using aide::HierarchicalId;
using aide::ToolWindowAnchor;
using aide::ToolWindowDescriptor;
using aide::ToolWindowSplit;
using Feature = aide::ApplicationConfig::Feature;

namespace
{
    // An Application with Tool Windows on, opening URLs through a mock
    // launcher; help is active unless the constructor is told otherwise.
    struct HelpToolWindowApplication
    {
        static aide::ApplicationConfig prepare(
            const std::shared_ptr<aide::test::MockUrlLauncher>& launcher,
            bool helpActive)
        {
            aide::Application::disableLoggingToConsole();
            aide::Application::setApplicationName("aide_test");
            aide::Application::setOrganizationName("aide_company");
            auto config = aide::ApplicationConfig{}
                              .setEnabled(Feature::ToolWindows, true)
                              .setUrlLauncher(launcher);
            if (helpActive) { config.setHelpBaseUrl(QUrl("https://x/help")); }
            return config;
        }

        explicit HelpToolWindowApplication(bool helpActive = true)
            : app{numberOfArgs, appName.data(), prepare(launcher, helpActive)}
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

        std::shared_ptr<aide::test::MockUrlLauncher> launcher{
            std::make_shared<aide::test::MockUrlLauncher>()};
        int numberOfArgs{1};
        // NOLINTNEXTLINE
        std::array<char*, 1> appName{{const_cast<char*>("aide_test")}};
        aide::Application app;
        QLineEdit* central{new QLineEdit("central content")};
    };

    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId PROJECT{HierarchicalId("Test Project")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HelpTopicId PROJECT_TOPIC{"project-window"};

    ToolWindowDescriptor project()
    {
        return ToolWindowDescriptor{PROJECT, "Project"};
    }

    QAbstractButton* visibleButton(const QWidget& window, const QString& name)
    {
        for (auto* button : window.findChildren<QAbstractButton*>(name)) {
            if (button->isVisible()) { return button; }
        }
        return nullptr;
    }

    QAbstractButton* optionsButton(const QWidget& window,
                                   const HierarchicalId& id)
    {
        return visibleButton(
            window,
            QString("aide_toolWindowOptions/%1").arg(id.name().c_str()));
    }

    // ADS elides a tab title that does not fit (e.g. "Proj…", depending on
    // the platform's font) and keeps the full title in its tooltip.
    QLabel* visibleLabelWithText(const QWidget& window, const QString& text)
    {
        for (auto* label : window.findChildren<QLabel*>()) {
            if (label->isVisible() &&
                (label->text() == text || label->toolTip() == text)) {
                return label;
            }
        }
        return nullptr;
    }

    // What a popup menu showed when it was opened: the menu itself and its
    // entries' texts (an empty string for a separator).
    struct OpenedMenu
    {
        QPointer<QMenu> menu;
        QStringList entries;
    };

    // Records and closes the popup menu @p open opens. Works for menus that
    // block in exec() as well as for popup().
    OpenedMenu openMenu(const std::function<void()>& open)
    {
        OpenedMenu opened;
        bool seen{false};
        QTimer timer;
        timer.setInterval(0);
        QObject::connect(&timer, &QTimer::timeout, &timer, [&] {
            auto* menu =
                qobject_cast<QMenu*>(QApplication::activePopupWidget());
            if (menu == nullptr) { return; }
            opened.menu = menu;
            for (const auto* action : menu->actions()) {
                opened.entries
                    << (action->isSeparator() ? QString{} : action->text());
            }
            seen = true;
            timer.stop();
            menu->close();
        });
        timer.start();
        open();
        REQUIRE(QTest::qWaitFor([&] { return seen; }));
        return opened;
    }

    // Opens the options menu through the "⋮" button.
    OpenedMenu openOptionsMenu(const QWidget& window, const HierarchicalId& id)
    {
        auto* const button = optionsButton(window, id);
        REQUIRE(button != nullptr);
        return openMenu([button] { button->click(); });
    }

    // Opens the menu a right-click on the title in the title bar opens.
    OpenedMenu openTitleContextMenu(const QWidget& window, const QString& title)
    {
        auto* const label = visibleLabelWithText(window, title);
        REQUIRE(label != nullptr);
        return openMenu([label] {
            const QPoint pos{1, 1};
            QContextMenuEvent event{QContextMenuEvent::Mouse, pos,
                                    label->mapToGlobal(pos)};
            QApplication::sendEvent(label, &event);
        });
    }

    QAction* actionWithText(const QMenu& menu, const QString& text)
    {
        for (auto* action : menu.actions()) {
            if (action->text() == text) { return action; }
        }
        return nullptr;
    }

    // Triggers the options-menu entry @p text of @p id, inside the submenu
    // @p submenu if that is not empty.
    void triggerOptionsEntry(const QWidget& window, const HierarchicalId& id,
                             const QString& submenu, const QString& text)
    {
        const auto opened = openOptionsMenu(window, id);
        REQUIRE(opened.menu != nullptr);
        const QMenu* menu = opened.menu;
        if (!submenu.isEmpty()) {
            const auto* const parent = actionWithText(*menu, submenu);
            REQUIRE(parent != nullptr);
            menu = parent->menu();
            REQUIRE(menu != nullptr);
        }
        auto* const action = actionWithText(*menu, text);
        REQUIRE(action != nullptr);
        action->trigger();
    }
} // namespace

TEST_CASE("Declared Help Topics include the Tool Windows' topics",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const HelpToolWindowApplication fixture;
    fixture.manager().registerToolWindow(project().setHelpTopic(PROJECT_TOPIC),
                                         new QLabel("project"));

    const auto topics = fixture.app.declaredHelpTopics();

    REQUIRE(std::ranges::find(topics, PROJECT_TOPIC) != topics.end());
}

TEST_CASE("Context Help inside a Tool Window opens its Help Topic",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const HelpToolWindowApplication fixture;
    auto* const content = new QLineEdit;
    fixture.manager().registerToolWindow(
        project().setHelpTopic(PROJECT_TOPIC).setInitiallyVisible(true),
        content);
    fixture.showMainWindow();
    content->setFocus();

    QTest::keySequence(content, QKeySequence(QKeySequence::HelpContents));

    REQUIRE(fixture.launcher->lastRequestedUrl ==
            std::string("https://x/help/project-window/"));
}

TEST_CASE("The options button and a title right-click open the same menu",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const HelpToolWindowApplication fixture;
    fixture.manager().registerToolWindow(project().setInitiallyVisible(true),
                                         new QLabel("project"));
    fixture.showMainWindow();

    const auto* const button = optionsButton(fixture.mainWindow(), PROJECT);
    REQUIRE(button != nullptr);
    REQUIRE(button->toolTip() == "Options");

    const auto fromButton = openOptionsMenu(fixture.mainWindow(), PROJECT);
    const auto fromTitle =
        openTitleContextMenu(fixture.mainWindow(), "Project");

    REQUIRE(fromButton.menu != nullptr);
    REQUIRE(fromButton.menu == fromTitle.menu);
    REQUIRE(fromButton.entries.contains("Move To"));
    REQUIRE(fromButton.entries == fromTitle.entries);
}

TEST_CASE("Client title actions are buttons before the options button",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const HelpToolWindowApplication fixture;
    fixture.manager().registerToolWindow(project().setInitiallyVisible(true),
                                         new QLabel("project"));
    auto* const refresh = new QAction("Refresh");
    refresh->setObjectName("test_refresh");
    int triggered{0};
    QObject::connect(refresh, &QAction::triggered, refresh,
                     [&triggered] { ++triggered; });

    REQUIRE(fixture.manager().addTitleAction(PROJECT, refresh));
    fixture.showMainWindow();

    auto* const button = visibleButton(fixture.mainWindow(), "test_refresh");
    REQUIRE(button != nullptr);
    REQUIRE(button->toolTip() == "Refresh");
    REQUIRE(button->x() < optionsButton(fixture.mainWindow(), PROJECT)->x());
    button->click();
    REQUIRE(triggered == 1);
}

TEST_CASE("A title action for an unregistered Tool Window is deleted",
          "[Application]")
{
    const HelpToolWindowApplication fixture;
    const QPointer<QAction> action{new QAction("Refresh")};

    REQUIRE_FALSE(fixture.manager().addTitleAction(PROJECT, action));
    REQUIRE(action.isNull());
    REQUIRE(fixture.manager().optionsMenu(PROJECT) == nullptr);
}

TEST_CASE("Client options-menu entries come first, above a separator",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const HelpToolWindowApplication fixture;
    fixture.manager().registerToolWindow(project().setInitiallyVisible(true),
                                         new QLabel("project"));
    auto* const container = fixture.manager().optionsMenu(PROJECT);
    REQUIRE(container != nullptr);
    container->menu()->addAction("Collapse All");
    container->menu()->addAction("Expand All");
    fixture.showMainWindow();

    const auto opened = openOptionsMenu(fixture.mainWindow(), PROJECT);

    REQUIRE(opened.entries.size() > 3);
    REQUIRE(opened.entries.mid(0, 3) ==
            QStringList{"Collapse All", "Expand All", QString{}});
}

TEST_CASE("Move To offers the other five places", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const HelpToolWindowApplication fixture;
    fixture.manager().registerToolWindow(project().setInitiallyVisible(true),
                                         new QLabel("project"));
    fixture.showMainWindow();
    const auto opened = openOptionsMenu(fixture.mainWindow(), PROJECT);
    REQUIRE(opened.menu != nullptr);
    const auto* const moveTo = actionWithText(*opened.menu, "Move To");
    REQUIRE(moveTo != nullptr);
    REQUIRE(moveTo->menu() != nullptr);

    QStringList places;
    for (const auto* place : moveTo->menu()->actions()) {
        places << place->text();
    }

    REQUIRE(places == QStringList{"Left Bottom", "Right Top", "Right Bottom",
                                  "Bottom Left", "Bottom Right"});
}

TEST_CASE("Move To moves the Tool Window and hides the one already there",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const HelpToolWindowApplication fixture;
    const HierarchicalId structure{"Test Structure"};
    auto* const content = new QLabel("project");
    fixture.manager().registerToolWindow(project().setInitiallyVisible(true),
                                         content);
    fixture.manager().registerToolWindow(
        ToolWindowDescriptor{structure, "Structure"}
            .setDefaultPlace(ToolWindowAnchor::Right,
                             ToolWindowSplit::Secondary)
            .setInitiallyVisible(true),
        new QLabel("structure"));
    fixture.showMainWindow();

    triggerOptionsEntry(fixture.mainWindow(), PROJECT, "Move To",
                        "Right Bottom");

    REQUIRE(fixture.manager().anchor(PROJECT) == ToolWindowAnchor::Right);
    REQUIRE(fixture.manager().split(PROJECT) == ToolWindowSplit::Secondary);
    REQUIRE(fixture.manager().isVisible(PROJECT));
    REQUIRE_FALSE(fixture.manager().isVisible(structure));
    REQUIRE(QTest::qWaitFor([&] { return content->isVisible(); }));
    REQUIRE(content->mapTo(&fixture.mainWindow(), QPoint{0, 0}).x() >
            fixture.central->mapTo(&fixture.mainWindow(), QPoint{0, 0}).x());
}

TEST_CASE("moveTo() moves a hidden Tool Window without showing it",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const HelpToolWindowApplication fixture;
    fixture.manager().registerToolWindow(project(), new QLabel("project"));

    fixture.manager().moveTo(PROJECT, ToolWindowAnchor::Bottom,
                             ToolWindowSplit::Secondary);

    REQUIRE(fixture.manager().anchor(PROJECT) == ToolWindowAnchor::Bottom);
    REQUIRE(fixture.manager().split(PROJECT) == ToolWindowSplit::Secondary);
    REQUIRE_FALSE(fixture.manager().isVisible(PROJECT));
}

TEST_CASE("Moving a hidden Tool Window moves its Tool Window Bar button",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const HelpToolWindowApplication fixture;
    fixture.manager().registerToolWindow(project(), new QLabel("project"));

    fixture.manager().moveTo(PROJECT, ToolWindowAnchor::Right,
                             ToolWindowSplit::Primary);

    const auto* const rightBar =
        fixture.mainWindow().findChild<QWidget*>("aide_toolWindowBar/Right");
    const auto* const button = fixture.mainWindow().findChild<QWidget*>(
        QString("aide_toolWindowBarButton/%1").arg(PROJECT.name().c_str()));
    REQUIRE(rightBar != nullptr);
    REQUIRE(button != nullptr);
    REQUIRE(rightBar->isAncestorOf(button));
}

TEST_CASE("Help in the options menu opens the Tool Window's Help Topic",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const HelpToolWindowApplication fixture;
    fixture.manager().registerToolWindow(
        project().setHelpTopic(PROJECT_TOPIC).setInitiallyVisible(true),
        new QLabel("project"));
    fixture.showMainWindow();

    triggerOptionsEntry(fixture.mainWindow(), PROJECT, {}, "Help");

    REQUIRE(fixture.launcher->lastRequestedUrl ==
            std::string("https://x/help/project-window/"));
}

TEST_CASE("The options menu offers no Help without a Help Topic",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const HelpToolWindowApplication fixture;
    fixture.manager().registerToolWindow(project().setInitiallyVisible(true),
                                         new QLabel("project"));
    fixture.showMainWindow();

    const auto opened = openOptionsMenu(fixture.mainWindow(), PROJECT);

    REQUIRE(opened.entries.contains("Move To"));
    REQUIRE_FALSE(opened.entries.contains("Help"));
}

TEST_CASE("The options menu offers no Help while help is inactive",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const HelpToolWindowApplication fixture{false};
    fixture.manager().registerToolWindow(
        project().setHelpTopic(PROJECT_TOPIC).setInitiallyVisible(true),
        new QLabel("project"));
    fixture.showMainWindow();

    const auto opened = openOptionsMenu(fixture.mainWindow(), PROJECT);

    REQUIRE(opened.entries.contains("Move To"));
    REQUIRE_FALSE(opened.entries.contains("Help"));
}
