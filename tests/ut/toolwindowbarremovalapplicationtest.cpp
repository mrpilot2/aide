#include <array>
#include <functional>

#include <catch2/catch_test_macros.hpp>

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QIcon>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QPixmap>
#include <QPointer>
#include <QStringList>
#include <QTest>
#include <QTimer>
#include <QWidget>

#include <aide/aideconstants.hpp>
#include <aide/application.hpp>
#include <aide/applicationconfig.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/toolwindowdescriptor.hpp>
#include <aide/toolwindowmanagerinterface.hpp>

using aide::HierarchicalId;
using aide::ToolWindowAnchor;
using aide::ToolWindowDescriptor;
using aide::ToolWindowSplit;
using aide::constants::CONSTANTS;
using Feature = aide::ApplicationConfig::Feature;

namespace
{
    // An Application with Tool Windows on and a central widget.
    struct BarRemovalApplication
    {
        static aide::ApplicationConfig prepare()
        {
            aide::Application::disableLoggingToConsole();
            aide::Application::setApplicationName("aide_test");
            aide::Application::setOrganizationName("aide_company");
            return aide::ApplicationConfig{}.setEnabled(Feature::ToolWindows,
                                                        true);
        }

        BarRemovalApplication()
        {
            app.mainWindow()->setCentralWidget(new QLabel("central"));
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

        void add(const ToolWindowDescriptor& descriptor) const
        {
            REQUIRE(manager().registerToolWindow(
                descriptor, new QLabel(descriptor.id().name().c_str())));
        }

        [[nodiscard]] QAction* activateAction(const char* name) const
        {
            auto* const action =
                app.actionRegistry()
                    ->action(CONSTANTS().WINDOW_TOOL_WINDOWS.addLevel(name))
                    .value_or(nullptr);
            REQUIRE(action != nullptr);
            return action;
        }

        int numberOfArgs{1};
        // NOLINTNEXTLINE
        std::array<char*, 1> appName{{const_cast<char*>("aide_test")}};
        aide::Application app{numberOfArgs, appName.data(), prepare()};
    };

    constexpr const char* PROJECT_NAME{"Project"};
    constexpr const char* STRUCTURE_NAME{"Structure"};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId PROJECT{HierarchicalId(PROJECT_NAME)};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId STRUCTURE{HierarchicalId(STRUCTURE_NAME)};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const QKeySequence ALT_1{Qt::ALT | Qt::Key_1};

    ToolWindowDescriptor project()
    {
        return ToolWindowDescriptor{PROJECT, PROJECT_NAME};
    }

    ToolWindowDescriptor structure()
    {
        return ToolWindowDescriptor{STRUCTURE, STRUCTURE_NAME};
    }

    QAbstractButton* visibleButton(const QWidget& window, const QString& name)
    {
        for (auto* button : window.findChildren<QAbstractButton*>(name)) {
            if (button->isVisible()) { return button; }
        }
        return nullptr;
    }

    QAbstractButton* barButton(const QWidget& window, const char* name)
    {
        return visibleButton(window,
                             QString("aide_toolWindowBarButton/%1").arg(name));
    }

    QAbstractButton* moreButton(const QWidget& window)
    {
        return visibleButton(window, "aide_moreToolWindows");
    }

    // What a popup menu showed when it was opened.
    struct OpenedMenu
    {
        QPointer<QMenu> menu;
        QStringList entries;
    };

    // Records and closes the popup menu @p open opens.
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

    QAction* actionWithText(const QMenu& menu, const QString& text)
    {
        for (auto* action : menu.actions()) {
            if (action->text() == text) { return action; }
        }
        return nullptr;
    }

    // Triggers "Remove from Sidebar" in the options menu of @p id.
    void removeFromBar(const QWidget& window, const HierarchicalId& id)
    {
        auto* const button = visibleButton(
            window,
            QString("aide_toolWindowOptions/%1").arg(id.name().c_str()));
        REQUIRE(button != nullptr);
        const auto opened = openMenu([button] { button->click(); });
        REQUIRE(opened.menu != nullptr);
        auto* const action =
            actionWithText(*opened.menu, "Remove from Sidebar");
        REQUIRE(action != nullptr);
        action->trigger();
    }

    OpenedMenu openMoreMenu(const QWidget& window)
    {
        auto* const button = moreButton(window);
        REQUIRE(button != nullptr);
        return openMenu([button] { button->click(); });
    }
} // namespace

TEST_CASE("Remove from Sidebar hides the Tool Window and removes its button",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const BarRemovalApplication fixture;
    fixture.add(project().setInitiallyVisible(true));
    fixture.showMainWindow();
    REQUIRE_FALSE(fixture.manager().isRemovedFromBar(PROJECT));

    removeFromBar(fixture.mainWindow(), PROJECT);

    REQUIRE_FALSE(fixture.manager().isVisible(PROJECT));
    REQUIRE(fixture.manager().isRemovedFromBar(PROJECT));
    REQUIRE(barButton(fixture.mainWindow(), PROJECT_NAME) == nullptr);
}

TEST_CASE("More Tool Windows shows a disabled placeholder when none is removed",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const BarRemovalApplication fixture;
    fixture.showMainWindow();

    // Visible even without any Tool Window.
    const auto* const button = moreButton(fixture.mainWindow());
    REQUIRE(button != nullptr);
    REQUIRE(button->toolTip() == "More Tool Windows");

    const auto opened = openMoreMenu(fixture.mainWindow());

    REQUIRE(opened.entries == QStringList{"No hidden tool windows"});
    REQUIRE_FALSE(opened.menu->actions().front()->isEnabled());
}

TEST_CASE("More Tool Windows lists the removed Tool Windows only",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    constexpr int iconSize{16};
    const BarRemovalApplication fixture;
    QPixmap pixmap{iconSize, iconSize};
    pixmap.fill(Qt::red);
    fixture.add(project()
                    .setIcon(QIcon{pixmap})
                    .setDefaultShortcut(ALT_1)
                    .setInitiallyVisible(true));
    fixture.add(structure().setDefaultPlace(ToolWindowAnchor::Right,
                                            ToolWindowSplit::Primary));
    fixture.showMainWindow();

    removeFromBar(fixture.mainWindow(), PROJECT);
    const auto opened = openMoreMenu(fixture.mainWindow());

    REQUIRE(opened.entries == QStringList{PROJECT_NAME});
    const auto* const entry = opened.menu->actions().front();
    REQUIRE(entry->isEnabled());
    REQUIRE_FALSE(entry->icon().isNull());
    REQUIRE(entry->shortcut() == ALT_1);
}

TEST_CASE("Choosing a removed Tool Window in More Tool Windows restores it",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const BarRemovalApplication fixture;
    fixture.add(project()
                    .setDefaultPlace(ToolWindowAnchor::Right,
                                     ToolWindowSplit::Secondary)
                    .setInitiallyVisible(true));
    fixture.showMainWindow();
    removeFromBar(fixture.mainWindow(), PROJECT);

    const auto opened = openMoreMenu(fixture.mainWindow());
    REQUIRE(opened.menu != nullptr);
    auto* const entry = actionWithText(*opened.menu, PROJECT_NAME);
    REQUIRE(entry != nullptr);
    entry->trigger();

    REQUIRE(fixture.manager().isVisible(PROJECT));
    REQUIRE_FALSE(fixture.manager().isRemovedFromBar(PROJECT));
    REQUIRE(fixture.manager().anchor(PROJECT) == ToolWindowAnchor::Right);
    REQUIRE(fixture.manager().split(PROJECT) == ToolWindowSplit::Secondary);
    const auto* const button = barButton(fixture.mainWindow(), PROJECT_NAME);
    REQUIRE(button != nullptr);
    REQUIRE(button->parentWidget()->objectName() == "aide_toolWindowBar/Right");
    REQUIRE(openMoreMenu(fixture.mainWindow()).entries ==
            QStringList{"No hidden tool windows"});
}

TEST_CASE("A removed Tool Window's shortcut puts it back on its bar",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const BarRemovalApplication fixture;
    fixture.add(project().setDefaultShortcut(ALT_1).setInitiallyVisible(true));
    fixture.showMainWindow();
    removeFromBar(fixture.mainWindow(), PROJECT);
    // The offscreen platform leaves the closed options menu active.
    fixture.mainWindow().activateWindow();
    REQUIRE(QTest::qWaitFor([&fixture] {
        return QApplication::activeWindow() == &fixture.mainWindow();
    }));

    QTest::keyClick(&fixture.mainWindow(), Qt::Key_1, Qt::AltModifier);

    REQUIRE(fixture.manager().isVisible(PROJECT));
    REQUIRE_FALSE(fixture.manager().isRemovedFromBar(PROJECT));
    REQUIRE(barButton(fixture.mainWindow(), PROJECT_NAME) != nullptr);
}

namespace
{
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId JUMP_TO_LAST{
        CONSTANTS()
            .MENU_WINDOW.addLevel("Active Tool Window")
            .addLevel("Jump to Last Tool Window")};

    // The Window menu's Tool Windows submenu, brought up to date by opening
    // it as a popup.
    QMenu* toolWindowsSubmenu(const aide::core::MainWindowInterface& window)
    {
        for (const auto* menuAction : window.menuBar()->actions()) {
            if (menuAction->text() != "&Window") { continue; }
            const auto* const windowMenu = menuAction->menu();
            REQUIRE(windowMenu != nullptr);
            auto* const submenu =
                actionWithText(*windowMenu, "Tool Windows")->menu();
            REQUIRE(submenu != nullptr);
            submenu->popup(QPoint{});
            submenu->close();
            return submenu;
        }
        return nullptr;
    }
} // namespace

TEST_CASE("The Window menu's Tool Windows submenu restores a removed one",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const BarRemovalApplication fixture;
    fixture.add(project().setInitiallyVisible(true));
    fixture.add(structure());
    fixture.showMainWindow();
    removeFromBar(fixture.mainWindow(), PROJECT);
    auto* const toolWindows = toolWindowsSubmenu(fixture.mainWindow());
    REQUIRE(toolWindows != nullptr);
    auto* const entry = actionWithText(*toolWindows, PROJECT_NAME);
    REQUIRE(entry != nullptr);

    entry->trigger();

    REQUIRE(fixture.manager().isVisible(PROJECT));
    REQUIRE_FALSE(fixture.manager().isRemovedFromBar(PROJECT));
    REQUIRE(barButton(fixture.mainWindow(), PROJECT_NAME) != nullptr);
}

TEST_CASE("Jump to Last Tool Window puts a removed one back on its bar",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const BarRemovalApplication fixture;
    fixture.add(project().setInitiallyVisible(true));
    fixture.showMainWindow();
    fixture.activateAction(PROJECT_NAME)->trigger();
    REQUIRE(fixture.manager().activeToolWindow() == PROJECT);
    removeFromBar(fixture.mainWindow(), PROJECT);
    auto* const jump =
        fixture.app.actionRegistry()->action(JUMP_TO_LAST).value_or(nullptr);
    REQUIRE(jump != nullptr);
    REQUIRE(jump->isEnabled());

    jump->trigger();

    REQUIRE(fixture.manager().isVisible(PROJECT));
    REQUIRE_FALSE(fixture.manager().isRemovedFromBar(PROJECT));
    REQUIRE(barButton(fixture.mainWindow(), PROJECT_NAME) != nullptr);
}
