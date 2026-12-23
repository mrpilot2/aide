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
#include <aide/mainwindowinterface.hpp>
#include <aide/toolwindowdescriptor.hpp>
#include <aide/toolwindowmanagerinterface.hpp>

#include "toolwindowtestfixture.hpp"

using aide::HierarchicalId;
using aide::ToolWindowAnchor;
using aide::ToolWindowDescriptor;
using aide::ToolWindowSplit;
using aide::constants::CONSTANTS;

namespace
{
    using aide::test::barButton;
    using aide::test::entry;
    using aide::test::OpenedMenu;
    using aide::test::openMenu;
    using aide::test::removeFromBar;
    using aide::test::visibleButton;

    // An Application with Tool Windows on and a central widget.
    struct BarRemovalApplication : aide::test::ToolWindowTestApplication
    {
        BarRemovalApplication()
        {
            app.mainWindow()->setCentralWidget(new QLabel("central"));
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

    QAbstractButton* moreButton(const QWidget& window)
    {
        return visibleButton(window, "aide_moreToolWindows");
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
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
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
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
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
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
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
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const BarRemovalApplication fixture;
    fixture.add(project()
                    .setDefaultPlace(ToolWindowAnchor::Right,
                                     ToolWindowSplit::Secondary)
                    .setInitiallyVisible(true));
    fixture.showMainWindow();
    removeFromBar(fixture.mainWindow(), PROJECT);

    const auto opened = openMoreMenu(fixture.mainWindow());
    REQUIRE(opened.menu != nullptr);
    auto* const found = entry(*opened.menu, PROJECT_NAME);
    REQUIRE(found != nullptr);
    found->trigger();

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
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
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
            auto* const submenu = entry(*windowMenu, "Tool Windows")->menu();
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
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const BarRemovalApplication fixture;
    fixture.add(project().setInitiallyVisible(true));
    fixture.add(structure());
    fixture.showMainWindow();
    removeFromBar(fixture.mainWindow(), PROJECT);
    auto* const toolWindows = toolWindowsSubmenu(fixture.mainWindow());
    REQUIRE(toolWindows != nullptr);
    auto* const found = entry(*toolWindows, PROJECT_NAME);
    REQUIRE(found != nullptr);

    found->trigger();

    REQUIRE(fixture.manager().isVisible(PROJECT));
    REQUIRE_FALSE(fixture.manager().isRemovedFromBar(PROJECT));
    REQUIRE(barButton(fixture.mainWindow(), PROJECT_NAME) != nullptr);
}

TEST_CASE("Jump to Last Tool Window puts a removed one back on its bar",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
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
