#include <array>
#include <functional>
#include <memory>
#include <utility>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QPointer>
#include <QStringList>
#include <QTest>
#include <QTimer>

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
using ViewMode = aide::ToolWindowViewMode;
using Feature  = aide::ApplicationConfig::Feature;

namespace
{
    // An Application with Tool Windows on and a focusable central widget.
    struct ViewModeApplication
    {
        static aide::ApplicationConfig prepare()
        {
            aide::Application::disableLoggingToConsole();
            aide::Application::setApplicationName("aide_test");
            aide::Application::setOrganizationName("aide_company");
            return aide::ApplicationConfig{}.setEnabled(Feature::ToolWindows,
                                                        true);
        }

        ViewModeApplication()
            : app{numberOfArgs, appName.data(), prepare()}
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

        int numberOfArgs{1};
        // NOLINTNEXTLINE
        std::array<char*, 1> appName{{const_cast<char*>("aide_test")}};
        aide::Application app;
        QLineEdit* central{new QLineEdit("central content")};
    };

    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId PROJECT{HierarchicalId("Test Project")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId STRUCTURE{HierarchicalId("Test Structure")};

    // A view mode application with a visible Project Tool Window at Left
    // Top holding a focusable line edit.
    struct ProjectToolWindow : ViewModeApplication
    {
        ProjectToolWindow()
        {
            manager().registerToolWindow(
                ToolWindowDescriptor{PROJECT, "Project"}.setInitiallyVisible(
                    true),
                project);
            showMainWindow();
        }

        QLineEdit* project{new QLineEdit("project content")};
    };

    QAbstractButton* visibleButton(const QWidget& window, const QString& name)
    {
        for (auto* button : window.findChildren<QAbstractButton*>(name)) {
            if (button->isVisible()) { return button; }
        }
        return nullptr;
    }

    QAction* actionWithText(const QMenu& menu, const QString& text)
    {
        for (auto* action : menu.actions()) {
            if (action->text() == text) { return action; }
        }
        return nullptr;
    }

    QStringList entries(const QMenu& menu)
    {
        QStringList texts;
        for (const auto* action : menu.actions()) {
            texts << (action->isSeparator() ? QString{} : action->text());
        }
        return texts;
    }

    // The texts of the checked entries of @p menu.
    QStringList checkedEntries(const QMenu& menu)
    {
        QStringList texts;
        for (const auto* action : menu.actions()) {
            if (action->isChecked()) { texts << action->text(); }
        }
        return texts;
    }

    // What a popup menu showed: its entries (an empty string for a
    // separator), and those of its View Mode submenu with the checked ones.
    struct ShownMenu
    {
        QStringList entries;
        QStringList viewModes;
        QStringList checkedViewModes;
    };

    // Records the popup menu @p open opens, triggers the entry @p choose of
    // its View Mode submenu if that is not empty, and closes it. Works for
    // menus that block in exec() as well as for popup().
    ShownMenu showMenu(const std::function<void()>& open,
                       const QString& choose = {})
    {
        ShownMenu shown;
        QPointer<QAction> chosen;
        bool seen{false};
        QTimer timer;
        timer.setInterval(0);
        QObject::connect(&timer, &QTimer::timeout, &timer, [&] {
            auto* menu =
                qobject_cast<QMenu*>(QApplication::activePopupWidget());
            if (menu == nullptr) { return; }
            seen = true;
            timer.stop();
            shown.entries = entries(*menu);
            if (const auto* viewMode = actionWithText(*menu, "View Mode");
                viewMode != nullptr && viewMode->menu() != nullptr) {
                shown.viewModes        = entries(*viewMode->menu());
                shown.checkedViewModes = checkedEntries(*viewMode->menu());
                if (!choose.isEmpty()) {
                    chosen = actionWithText(*viewMode->menu(), choose);
                }
            }
            menu->close();
        });
        timer.start();
        open();
        REQUIRE(QTest::qWaitFor([&] { return seen; }));
        if (!choose.isEmpty()) {
            REQUIRE(chosen != nullptr);
            chosen->trigger();
        }
        return shown;
    }

    // Opens the options menu of @p id through its "⋮" button.
    ShownMenu showOptionsMenu(const QWidget& window, const HierarchicalId& id,
                              const QString& choose = {})
    {
        auto* const button = visibleButton(
            window,
            QString("aide_toolWindowOptions/%1").arg(id.name().c_str()));
        REQUIRE(button != nullptr);
        return showMenu([button] { button->click(); }, choose);
    }
} // namespace

TEST_CASE("The options menu offers the four View Modes first", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ProjectToolWindow fixture;

    const auto shown = showOptionsMenu(fixture.mainWindow(), PROJECT);

    REQUIRE(shown.entries.first() == "View Mode");
    REQUIRE(shown.viewModes ==
            QStringList{"Dock Pinned", "Dock Unpinned", "Float", "Window"});
    REQUIRE(shown.checkedViewModes == QStringList{"Dock Pinned"});
    REQUIRE(fixture.manager().viewMode(PROJECT) == ViewMode::DockPinned);
}

TEST_CASE("Choosing a View Mode in the options menu changes and checks it",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const auto [text, mode] =
        GENERATE(std::pair{"Dock Unpinned", ViewMode::DockUnpinned},
                 std::pair{"Float", ViewMode::Float},
                 std::pair{"Window", ViewMode::Window});
    const ProjectToolWindow fixture;

    showOptionsMenu(fixture.mainWindow(), PROJECT, text);

    REQUIRE(fixture.manager().viewMode(PROJECT) == mode);
    REQUIRE(fixture.manager().isVisible(PROJECT));
    fixture.manager().setViewMode(PROJECT, ViewMode::DockPinned);
    fixture.manager().setViewMode(PROJECT, mode);
    REQUIRE(showOptionsMenu(fixture.mainWindow(), PROJECT).checkedViewModes ==
            QStringList{text});
}

namespace
{
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId VIEW_MODE{
        CONSTANTS().WINDOW_ACTIVE_TOOL_WINDOW.addLevel("View Mode")};

    QMenu* submenu(const QMenu& menu, const QString& text)
    {
        const auto* const action = actionWithText(menu, text);
        return action == nullptr ? nullptr : action->menu();
    }

    // Window ▸ Active Tool Window.
    QMenu* activeToolWindowMenu(const aide::core::MainWindowInterface& window)
    {
        for (const auto* action : window.menuBar()->actions()) {
            if (action->text() == "&Window" && action->menu() != nullptr) {
                return submenu(*action->menu(), "Active Tool Window");
            }
        }
        return nullptr;
    }

    QAction* registeredAction(const ViewModeApplication& fixture,
                              const HierarchicalId& id)
    {
        auto* const action =
            fixture.app.actionRegistry()->action(id).value_or(nullptr);
        REQUIRE(action != nullptr);
        return action;
    }
} // namespace

TEST_CASE("Active Tool Window offers View Mode between Jump and Move To",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ProjectToolWindow fixture;
    const auto* const active = activeToolWindowMenu(fixture.mainWindow());
    REQUIRE(active != nullptr);
    const auto* const viewMode = submenu(*active, "View Mode");
    REQUIRE(viewMode != nullptr);

    const auto texts = entries(*active);
    REQUIRE(texts.indexOf("View Mode") ==
            texts.indexOf("Jump to Last Tool Window") + 1);
    REQUIRE(texts.indexOf("Move To") == texts.indexOf("View Mode") + 1);
    REQUIRE(entries(*viewMode) ==
            QStringList{"Dock Pinned", "Dock Unpinned", "Float", "Window"});
}

TEST_CASE("Active Tool Window View Mode changes the Active Tool Window's mode",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const auto [level, mode] =
        GENERATE(std::pair{"Dock Unpinned", ViewMode::DockUnpinned},
                 std::pair{"Float", ViewMode::Float},
                 std::pair{"Window", ViewMode::Window},
                 std::pair{"Dock Pinned", ViewMode::DockPinned});
    const ProjectToolWindow fixture;
    fixture.manager().activate(PROJECT);
    REQUIRE(fixture.manager().activeToolWindow() == PROJECT);
    if (mode == ViewMode::DockPinned) {
        fixture.manager().setViewMode(PROJECT, ViewMode::Float);
    }
    auto* const action = registeredAction(fixture, VIEW_MODE.addLevel(level));
    REQUIRE(action->isEnabled());
    REQUIRE_FALSE(action->isChecked());

    action->trigger();

    REQUIRE(fixture.manager().viewMode(PROJECT) == mode);
    REQUIRE(action->isChecked());
}

TEST_CASE("Active Tool Window View Mode is disabled without one",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ProjectToolWindow fixture;
    REQUIRE_FALSE(fixture.manager().activeToolWindow().has_value());

    REQUIRE_FALSE(
        registeredAction(fixture, VIEW_MODE.addLevel("Float"))->isEnabled());
    REQUIRE_FALSE(registeredAction(fixture, VIEW_MODE.addLevel("Dock Pinned"))
                      ->isChecked());
}
