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
#include <QSettings>
#include <QStringList>
#include <QTest>
#include <QTimer>
#include <QVariant>

#include <aide/aideconstants.hpp>
#include <aide/application.hpp>
#include <aide/applicationconfig.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/toolwindowdescriptor.hpp>
#include <aide/toolwindowmanagerinterface.hpp>

using aide::HierarchicalId;
using aide::ToolWindowDescriptor;
using aide::constants::CONSTANTS;
using ViewMode = aide::ToolWindowViewMode;
using Feature  = aide::ApplicationConfig::Feature;

namespace
{
    // The stored Tool Window arrangement holds each View Mode. Without it
    // every Application starts with its Tool Windows Dock Pinned, not in the
    // View Mode the previous test left; the guard puts it back afterwards.
    class StoredArrangementGuard
    {
    public:
        StoredArrangementGuard()
        {
            const auto settings = openSettings();
            m_previous          = settings->value(KEY);
            settings->remove(KEY);
        }

        ~StoredArrangementGuard()
        {
            const auto settings = openSettings();
            if (m_previous.isValid()) {
                settings->setValue(KEY, m_previous);
            } else {
                settings->remove(KEY);
            }
        }

        StoredArrangementGuard(const StoredArrangementGuard&) = delete;
        StoredArrangementGuard& operator=(const StoredArrangementGuard&) =
            delete;
        StoredArrangementGuard(StoredArrangementGuard&&)            = delete;
        StoredArrangementGuard& operator=(StoredArrangementGuard&&) = delete;

    private:
        static constexpr const char* KEY{"State/ToolWindows"};

        static std::unique_ptr<QSettings> openSettings()
        {
            return std::make_unique<QSettings>("aide_company",
                                               "aide_test_unversionable");
        }

        QVariant m_previous;
    };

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

        // Before app: clears the stored arrangement before it starts and
        // restores it after it is gone.
        StoredArrangementGuard storedArrangement;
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
        const auto name =
            QString("aide_toolWindowOptions/%1").arg(id.name().c_str());
        // A title bar that was just created shows its buttons a moment
        // later.
        QAbstractButton* button{nullptr};
        REQUIRE(QTest::qWaitFor([&] {
            button = visibleButton(window, name);
            return button != nullptr;
        }));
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
    INFO(text);
    const ProjectToolWindow fixture;

    showOptionsMenu(fixture.mainWindow(), PROJECT, text);

    REQUIRE(fixture.manager().viewMode(PROJECT) == mode);
    REQUIRE(fixture.manager().isVisible(PROJECT));
    REQUIRE(fixture.project->isVisible());
    // A floating Tool Window has its title bar in its own window.
    REQUIRE(
        showOptionsMenu(*fixture.project->window(), PROJECT).checkedViewModes ==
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

TEST_CASE("Active Tool Window offers View Mode between Maximize and Move To",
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
            texts.indexOf("Maximize Tool Window") + 1);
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

namespace
{
    // Waits until keyboard focus is in @p widget.
    bool waitForFocus(const QWidget* widget)
    {
        return QTest::qWaitFor(
            [widget] { return QApplication::focusWidget() == widget; });
    }

    QAbstractButton* barButton(const QWidget& window, const HierarchicalId& id)
    {
        return visibleButton(
            window,
            QString("aide_toolWindowBarButton/%1").arg(id.name().c_str()));
    }

    int leftIn(const QWidget& window, const QWidget& widget)
    {
        return widget.mapTo(&window, QPoint{0, 0}).x();
    }
} // namespace

TEST_CASE("Dock Unpinned hides when the focus leaves the Tool Window",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ProjectToolWindow fixture;
    fixture.manager().setViewMode(PROJECT, ViewMode::DockUnpinned);
    fixture.manager().activate(PROJECT);
    REQUIRE(waitForFocus(fixture.project));
    REQUIRE(fixture.project->isVisible());

    fixture.central->setFocus();

    REQUIRE_FALSE(fixture.manager().isVisible(PROJECT));
    REQUIRE_FALSE(fixture.project->isVisible());
    REQUIRE(fixture.manager().viewMode(PROJECT) == ViewMode::DockUnpinned);
}

TEST_CASE("The bar button toggles a Dock Unpinned Tool Window", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ProjectToolWindow fixture;
    fixture.manager().setViewMode(PROJECT, ViewMode::DockUnpinned);
    fixture.manager().hide(PROJECT);
    auto* const button = barButton(fixture.mainWindow(), PROJECT);
    REQUIRE(button != nullptr);

    button->click();
    REQUIRE(fixture.manager().isVisible(PROJECT));
    REQUIRE(fixture.project->isVisible());
    REQUIRE(button->isChecked());
    REQUIRE(waitForFocus(fixture.project));

    button->click();
    REQUIRE_FALSE(fixture.manager().isVisible(PROJECT));
    REQUIRE_FALSE(fixture.project->isVisible());
    REQUIRE_FALSE(button->isChecked());
}

TEST_CASE("A Dock Unpinned title bar has only aIDE's buttons", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ProjectToolWindow fixture;
    fixture.manager().setViewMode(PROJECT, ViewMode::DockUnpinned);
    const auto& window = fixture.mainWindow();
    REQUIRE(QTest::qWaitFor([&window] {
        return visibleButton(window, "aide_toolWindowOptions/Test Project") !=
               nullptr;
    }));

    QStringList shown;
    for (const auto* button : window.findChildren<QAbstractButton*>()) {
        if (button->isVisible() &&
            button->objectName().startsWith("dockArea")) {
            shown << button->objectName();
        }
    }
    REQUIRE(shown.isEmpty());
}

TEST_CASE("A Dock Unpinned Tool Window slides over the central area",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ProjectToolWindow fixture;
    const auto& window   = fixture.mainWindow();
    const int pinnedLeft = leftIn(window, *fixture.central);

    fixture.manager().setViewMode(PROJECT, ViewMode::DockUnpinned);

    // The central area takes the room back, and the Tool Window lies over
    // its left edge.
    REQUIRE(QTest::qWaitFor(
        [&] { return leftIn(window, *fixture.central) < pinnedLeft; }));
    REQUIRE(fixture.project->isVisible());
    REQUIRE(fixture.project->window() == &window);
    REQUIRE(leftIn(window, *fixture.project) <
            leftIn(window, *fixture.central) + fixture.central->width());
}

TEST_CASE("Float shows the Tool Window in a window kept above the main window",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ProjectToolWindow fixture;

    fixture.manager().setViewMode(PROJECT, ViewMode::Float);

    const auto* const window = fixture.project->window();
    REQUIRE(window != &fixture.mainWindow());
    REQUIRE(window->isVisible());
    REQUIRE(fixture.project->isVisible());
    // A window with a parent stays above it.
    REQUIRE(window->parentWidget() != nullptr);
    REQUIRE(window->parentWidget()->window() == &fixture.mainWindow());
    REQUIRE(fixture.manager().isVisible(PROJECT));
}

TEST_CASE("Window shows the Tool Window in an ordinary top-level window",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ProjectToolWindow fixture;

    fixture.manager().setViewMode(PROJECT, ViewMode::Window);

    const auto* const window = fixture.project->window();
    REQUIRE(window != &fixture.mainWindow());
    REQUIRE(window->isVisible());
    REQUIRE(fixture.project->isVisible());
    REQUIRE(window->parentWidget() == nullptr);
}

TEST_CASE("Dock Pinned puts a floating Tool Window back into the main window",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const auto mode =
        GENERATE(ViewMode::Float, ViewMode::Window, ViewMode::DockUnpinned);
    const ProjectToolWindow fixture;
    fixture.manager().setViewMode(PROJECT, mode);

    fixture.manager().setViewMode(PROJECT, ViewMode::DockPinned);

    REQUIRE(fixture.project->window() == &fixture.mainWindow());
    REQUIRE(fixture.project->isVisible());
    REQUIRE(fixture.manager().isVisible(PROJECT));
}

TEST_CASE("Closing a floating Tool Window's window hides the Tool Window",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const auto mode = GENERATE(ViewMode::Float, ViewMode::Window);
    const ProjectToolWindow fixture;
    fixture.manager().setViewMode(PROJECT, mode);
    auto* const window = fixture.project->window();

    window->close();

    REQUIRE_FALSE(fixture.manager().isVisible(PROJECT));
    REQUIRE_FALSE(window->isVisible());
    REQUIRE_FALSE(barButton(fixture.mainWindow(), PROJECT)->isChecked());

    fixture.manager().show(PROJECT);
    REQUIRE(fixture.project->window() == window);
    REQUIRE(window->isVisible());
    REQUIRE(fixture.manager().viewMode(PROJECT) == mode);
}

namespace
{
    // A view mode application with Project and Structure at Left Top,
    // both hidden, Project in the View Mode under test.
    struct TwoToolWindowsAtOnePlace : ViewModeApplication
    {
        explicit TwoToolWindowsAtOnePlace(ViewMode mode)
        {
            manager().registerToolWindow(
                ToolWindowDescriptor{PROJECT, "Project"}, project);
            manager().registerToolWindow(
                ToolWindowDescriptor{STRUCTURE, "Structure"}, structure);
            manager().setViewMode(PROJECT, mode);
            showMainWindow();
        }

        QLineEdit* project{new QLineEdit("project content")};
        QLineEdit* structure{new QLineEdit("structure content")};
    };
} // namespace

TEST_CASE("Activation works the same in every View Mode", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const auto mode = GENERATE(ViewMode::DockPinned, ViewMode::DockUnpinned,
                               ViewMode::Float, ViewMode::Window);
    const TwoToolWindowsAtOnePlace fixture{mode};

    fixture.manager().activate(PROJECT);
    REQUIRE(fixture.manager().isVisible(PROJECT));
    REQUIRE(fixture.manager().activeToolWindow() == PROJECT);
    REQUIRE(waitForFocus(fixture.project));

    fixture.manager().activate(PROJECT);
    REQUIRE_FALSE(fixture.manager().isVisible(PROJECT));
    REQUIRE_FALSE(fixture.project->isVisible());
    REQUIRE(waitForFocus(fixture.central));

    fixture.manager().show(PROJECT);
    fixture.manager().activate(PROJECT);
    REQUIRE(waitForFocus(fixture.project));
}

TEST_CASE("One Tool Window per Split holds in every View Mode", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const auto mode = GENERATE(ViewMode::DockPinned, ViewMode::DockUnpinned,
                               ViewMode::Float, ViewMode::Window);
    const TwoToolWindowsAtOnePlace fixture{mode};
    fixture.manager().show(PROJECT);

    fixture.manager().show(STRUCTURE);

    REQUIRE_FALSE(fixture.manager().isVisible(PROJECT));
    REQUIRE_FALSE(fixture.project->isVisible());
    REQUIRE(fixture.structure->isVisible());

    fixture.manager().show(PROJECT);

    REQUIRE(fixture.project->isVisible());
    REQUIRE_FALSE(fixture.manager().isVisible(STRUCTURE));
    REQUIRE_FALSE(fixture.structure->isVisible());
}

TEST_CASE("The main window's shortcuts work in a floating Tool Window",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const auto mode = GENERATE(ViewMode::Float, ViewMode::Window);
    const ViewModeApplication fixture;
    auto* const project = new QLineEdit;
    const QKeySequence shortcut{Qt::ALT | Qt::Key_1};
    fixture.manager().registerToolWindow(
        ToolWindowDescriptor{PROJECT, "Project"}.setDefaultShortcut(shortcut),
        project);
    fixture.manager().setViewMode(PROJECT, mode);
    fixture.showMainWindow();
    fixture.manager().activate(PROJECT);
    REQUIRE(QTest::qWaitForWindowActive(project->window()));
    REQUIRE(waitForFocus(project));

    // Activating the focused Tool Window hides it.
    QTest::keySequence(project, shortcut);

    REQUIRE_FALSE(fixture.manager().isVisible(PROJECT));
}
