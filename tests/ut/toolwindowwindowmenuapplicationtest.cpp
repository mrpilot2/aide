#include <array>
#include <optional>

#include <catch2/catch_test_macros.hpp>

#include <QAction>
#include <QKeySequence>
#include <QLineEdit>
#include <QList>
#include <QMenu>
#include <QMenuBar>
#include <QStringList>
#include <QTest>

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
using Feature   = aide::ApplicationConfig::Feature;
using Shortcuts = QList<QKeySequence>;

namespace
{
    // An Application with Tool Windows switched by @p toolWindows and a
    // focusable central widget.
    struct WindowMenuApplication
    {
        static aide::ApplicationConfig prepare(bool toolWindows)
        {
            aide::Application::disableLoggingToConsole();
            aide::Application::setApplicationName("aide_test");
            aide::Application::setOrganizationName("aide_company");
            return aide::ApplicationConfig{}.setEnabled(Feature::ToolWindows,
                                                        toolWindows);
        }

        explicit WindowMenuApplication(bool toolWindows = true)
            : app{numberOfArgs, appName.data(), prepare(toolWindows)}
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

        [[nodiscard]] QStringList menuBarTitles() const
        {
            QStringList titles;
            for (const auto* action : mainWindow().menuBar()->actions()) {
                titles << action->text();
            }
            return titles;
        }

        int numberOfArgs{1};
        // NOLINTNEXTLINE
        std::array<char*, 1> appName{{const_cast<char*>("aide_test")}};
        aide::Application app;
        QLineEdit* central{new QLineEdit("central content")};
    };
} // namespace

TEST_CASE("The Window menu sits between View and Help with Tool Windows on",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const WindowMenuApplication fixture;

    REQUIRE(fixture.menuBarTitles() ==
            QStringList{"&File", "&View", "&Window", "&Help"});
}

TEST_CASE("Without Tool Windows there is no Window menu", "[Application]")
{
    const WindowMenuApplication fixture{false};

    REQUIRE_FALSE(fixture.menuBarTitles().contains("&Window"));
}

namespace
{
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId PROJECT{HierarchicalId("Test Project")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId STRUCTURE{HierarchicalId("Test Structure")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId NOTES{HierarchicalId("Test Notes")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId LOG{HierarchicalId("Test Log")};

    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId ACTIVE_TOOL_WINDOW{
        CONSTANTS().MENU_WINDOW.addLevel("Active Tool Window")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId HIDE_ACTIVE{
        ACTIVE_TOOL_WINDOW.addLevel("Hide Active Tool Window")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId HIDE_SIDE{
        ACTIVE_TOOL_WINDOW.addLevel("Hide Side Tool Windows")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId HIDE_BOTTOM{
        ACTIVE_TOOL_WINDOW.addLevel("Hide Bottom Tool Windows")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId HIDE_ALL{
        ACTIVE_TOOL_WINDOW.addLevel("Hide All Windows")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId JUMP_TO_LAST{
        ACTIVE_TOOL_WINDOW.addLevel("Jump to Last Tool Window")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId MOVE_TO{ACTIVE_TOOL_WINDOW.addLevel("Move To")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId MOVE_TO_RIGHT_BOTTOM{MOVE_TO.addLevel("Right Bottom")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId MOVE_TO_LEFT_TOP{MOVE_TO.addLevel("Left Top")};

    QString name(const HierarchicalId& id)
    {
        return QString::fromStdString(id.name());
    }

    // A Window menu application with four visible Tool Windows: Project
    // (Left Top), Structure (Left Bottom), Notes (Right Top) and Log
    // (Bottom Left), each holding a focusable line edit.
    struct FourToolWindows : WindowMenuApplication
    {
        FourToolWindows()
        {
            add(PROJECT, "Project", ToolWindowAnchor::Left,
                ToolWindowSplit::Primary, project);
            add(STRUCTURE, "Structure", ToolWindowAnchor::Left,
                ToolWindowSplit::Secondary, structure);
            add(NOTES, "Notes", ToolWindowAnchor::Right,
                ToolWindowSplit::Primary, notes);
            add(LOG, "Log", ToolWindowAnchor::Bottom, ToolWindowSplit::Primary,
                log);
            showMainWindow();
        }

        void add(const HierarchicalId& id, const QString& title,
                 ToolWindowAnchor anchor, ToolWindowSplit split,
                 QLineEdit* content) const
        {
            manager().registerToolWindow(ToolWindowDescriptor{id, title}
                                             .setDefaultPlace(anchor, split)
                                             .setInitiallyVisible(true),
                                         content);
        }

        [[nodiscard]] QAction* action(const HierarchicalId& id) const
        {
            auto* const found =
                app.actionRegistry()->action(id).value_or(nullptr);
            REQUIRE(found != nullptr);
            return found;
        }

        void trigger(const HierarchicalId& id) const { action(id)->trigger(); }

        [[nodiscard]] QStringList visibleToolWindows() const
        {
            QStringList visible;
            for (const auto& id : manager().toolWindows()) {
                if (manager().isVisible(id)) { visible << name(id); }
            }
            return visible;
        }

        QLineEdit* project{new QLineEdit};
        QLineEdit* structure{new QLineEdit};
        QLineEdit* notes{new QLineEdit};
        QLineEdit* log{new QLineEdit};
    };

    QStringList entries(const QMenu& menu)
    {
        QStringList texts;
        for (const auto* action : menu.actions()) {
            texts << (action->isSeparator() ? QString{} : action->text());
        }
        return texts;
    }

    QMenu* submenu(const QMenu& menu, const QString& text)
    {
        for (const auto* action : menu.actions()) {
            if (action->text() == text) { return action->menu(); }
        }
        return nullptr;
    }

    QMenu* windowMenu(const aide::core::MainWindowInterface& window)
    {
        for (const auto* action : window.menuBar()->actions()) {
            if (action->text() == "&Window") { return action->menu(); }
        }
        return nullptr;
    }

    QMenu* windowSubmenu(const aide::core::MainWindowInterface& window,
                         const QString& text)
    {
        const auto* const menu = windowMenu(window);
        REQUIRE(menu != nullptr);
        return submenu(*menu, text);
    }

    // Opens @p menu as a popup, so it brings itself up to date, and returns
    // its entries.
    QStringList shownEntries(QMenu& menu)
    {
        menu.popup(QPoint{});
        auto texts = entries(menu);
        menu.close();
        return texts;
    }
} // namespace

TEST_CASE("The Window menu offers Active Tool Window and Tool Windows",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const FourToolWindows fixture;
    const auto* const window = windowMenu(fixture.mainWindow());
    REQUIRE(window != nullptr);
    const auto* const active = submenu(*window, "Active Tool Window");
    REQUIRE(active != nullptr);
    const auto* const moveTo = submenu(*active, "Move To");
    REQUIRE(moveTo != nullptr);

    REQUIRE(entries(*window) ==
            QStringList{"Layouts", "Active Tool Window", "Tool Windows"});
    REQUIRE(entries(*active) ==
            QStringList{"Hide Active Tool Window", "Hide Side Tool Windows",
                        "Hide Bottom Tool Windows", "Hide All Windows",
                        "Jump to Last Tool Window", "Maximize Tool Window",
                        "View Mode", "Move To", "Resize"});
    REQUIRE(entries(*moveTo) == QStringList{"Left Top", "Left Bottom",
                                            "Right Top", "Right Bottom",
                                            "Bottom Left", "Bottom Right"});
    const auto* const resize = submenu(*active, "Resize");
    REQUIRE(resize != nullptr);
    REQUIRE(entries(*resize) ==
            QStringList{"Stretch to Left", "Stretch to Right", "Stretch to Top",
                        "Stretch to Bottom"});
}

namespace
{
    // The default shortcuts of action @p id; nothing if it isn't registered.
    std::optional<Shortcuts> defaultShortcuts(
        const WindowMenuApplication& fixture, const HierarchicalId& id)
    {
        const auto& actions = fixture.app.actionRegistry()->actions();
        const auto it       = actions.find(id);
        if (it == actions.end()) { return {}; }
        return it->second.defaultKeySequences;
    }
} // namespace

TEST_CASE("Active Tool Window commands are in the Keymap with their shortcuts",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const WindowMenuApplication fixture;

    REQUIRE(defaultShortcuts(fixture, HIDE_ACTIVE) ==
            Shortcuts{QKeySequence(Qt::SHIFT | Qt::Key_Escape)});
    REQUIRE(defaultShortcuts(fixture, HIDE_ALL) ==
            Shortcuts{QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F12)});
    REQUIRE(defaultShortcuts(fixture, JUMP_TO_LAST) ==
            Shortcuts{QKeySequence(Qt::Key_F12)});
}

TEST_CASE(
    "Active Tool Window commands without a default shortcut are in the "
    "Keymap",
    "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const WindowMenuApplication fixture;

    REQUIRE(defaultShortcuts(fixture, HIDE_SIDE) == Shortcuts{});
    REQUIRE(defaultShortcuts(fixture, HIDE_BOTTOM) == Shortcuts{});
    REQUIRE(defaultShortcuts(fixture, MOVE_TO_RIGHT_BOTTOM) == Shortcuts{});
}

TEST_CASE("Without Tool Windows no Active Tool Window command is registered",
          "[Application]")
{
    const WindowMenuApplication fixture{false};

    REQUIRE_FALSE(
        fixture.app.actionRegistry()->actions().contains(HIDE_ACTIVE));
}

TEST_CASE("Hide Active Tool Window hides the Active Tool Window",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const FourToolWindows fixture;
    fixture.notes->setFocus();

    fixture.trigger(HIDE_ACTIVE);

    REQUIRE(fixture.visibleToolWindows() ==
            QStringList{name(PROJECT), name(STRUCTURE), name(LOG)});
    REQUIRE(fixture.central->hasFocus());
    REQUIRE_FALSE(fixture.manager().activeToolWindow().has_value());
    REQUIRE_FALSE(fixture.action(HIDE_ACTIVE)->isEnabled());
}

TEST_CASE("Hide Active Tool Window is disabled without an Active Tool Window",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const FourToolWindows fixture;
    REQUIRE_FALSE(fixture.action(HIDE_ACTIVE)->isEnabled());

    fixture.project->setFocus();

    REQUIRE(fixture.action(HIDE_ACTIVE)->isEnabled());
}

TEST_CASE("Hide Side Tool Windows hides the left and right Tool Windows",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const FourToolWindows fixture;
    REQUIRE(fixture.action(HIDE_SIDE)->isEnabled());

    fixture.trigger(HIDE_SIDE);

    REQUIRE(fixture.visibleToolWindows() == QStringList{name(LOG)});
    REQUIRE_FALSE(fixture.action(HIDE_SIDE)->isEnabled());
    REQUIRE(fixture.action(HIDE_BOTTOM)->isEnabled());
}

TEST_CASE("Hide Bottom Tool Windows hides the bottom Tool Windows",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const FourToolWindows fixture;
    REQUIRE(fixture.action(HIDE_BOTTOM)->isEnabled());

    fixture.trigger(HIDE_BOTTOM);

    REQUIRE(fixture.visibleToolWindows() ==
            QStringList{name(PROJECT), name(STRUCTURE), name(NOTES)});
    REQUIRE_FALSE(fixture.action(HIDE_BOTTOM)->isEnabled());
    REQUIRE(fixture.action(HIDE_SIDE)->isEnabled());
}

TEST_CASE("Hide All Windows hides every Tool Window", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const FourToolWindows fixture;
    REQUIRE(fixture.action(HIDE_ALL)->isEnabled());

    fixture.trigger(HIDE_ALL);

    REQUIRE(fixture.visibleToolWindows().isEmpty());
    REQUIRE_FALSE(fixture.action(HIDE_ALL)->isEnabled());
    REQUIRE_FALSE(fixture.action(HIDE_SIDE)->isEnabled());
    REQUIRE_FALSE(fixture.action(HIDE_BOTTOM)->isEnabled());
}

TEST_CASE(
    "Jump to Last Tool Window focuses it after the central area took "
    "focus",
    "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const FourToolWindows fixture;
    fixture.notes->setFocus();
    fixture.central->setFocus();

    fixture.trigger(JUMP_TO_LAST);

    REQUIRE(fixture.notes->hasFocus());
    REQUIRE(fixture.manager().activeToolWindow() == NOTES);
}

TEST_CASE("Jump to Last Tool Window reopens the last one after it was hidden",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const FourToolWindows fixture;
    fixture.notes->setFocus();
    fixture.trigger(HIDE_ACTIVE);
    fixture.central->setFocus();

    fixture.trigger(JUMP_TO_LAST);

    REQUIRE(fixture.manager().isVisible(NOTES));
    REQUIRE(fixture.notes->hasFocus());
    REQUIRE(fixture.manager().activeToolWindow() == NOTES);
}

TEST_CASE("Jump to Last Tool Window keeps a focused Tool Window open",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const FourToolWindows fixture;
    fixture.notes->setFocus();

    fixture.trigger(JUMP_TO_LAST);

    REQUIRE(fixture.manager().isVisible(NOTES));
    REQUIRE(fixture.notes->hasFocus());
}

TEST_CASE(
    "Jump to Last Tool Window is disabled until a Tool Window was "
    "active",
    "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const FourToolWindows fixture;
    REQUIRE_FALSE(fixture.action(JUMP_TO_LAST)->isEnabled());

    fixture.log->setFocus();
    fixture.central->setFocus();

    REQUIRE(fixture.action(JUMP_TO_LAST)->isEnabled());
}

TEST_CASE(
    "Jump to Last Tool Window is disabled once the last one is "
    "unregistered",
    "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const FourToolWindows fixture;
    fixture.log->setFocus();
    fixture.central->setFocus();

    fixture.manager().unregisterToolWindow(LOG);

    REQUIRE_FALSE(fixture.action(JUMP_TO_LAST)->isEnabled());
}

TEST_CASE("Move To moves the Active Tool Window", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const FourToolWindows fixture;
    fixture.project->setFocus();
    REQUIRE_FALSE(fixture.action(MOVE_TO_LEFT_TOP)->isEnabled());

    fixture.trigger(MOVE_TO_RIGHT_BOTTOM);

    REQUIRE(fixture.manager().anchor(PROJECT) == ToolWindowAnchor::Right);
    REQUIRE(fixture.manager().split(PROJECT) == ToolWindowSplit::Secondary);
    REQUIRE(fixture.manager().isVisible(PROJECT));
    REQUIRE_FALSE(fixture.action(MOVE_TO_RIGHT_BOTTOM)->isEnabled());
    REQUIRE(fixture.action(MOVE_TO_LEFT_TOP)->isEnabled());
}

TEST_CASE("Move To is disabled without an Active Tool Window", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const FourToolWindows fixture;

    REQUIRE_FALSE(fixture.action(MOVE_TO_RIGHT_BOTTOM)->isEnabled());
    REQUIRE_FALSE(fixture.action(MOVE_TO_LEFT_TOP)->isEnabled());
}

TEST_CASE("The Tool Windows submenu lists every registered Tool Window",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const FourToolWindows fixture;
    fixture.manager().unregisterToolWindow(STRUCTURE);
    auto* const toolWindows =
        windowSubmenu(fixture.mainWindow(), "Tool Windows");
    REQUIRE(toolWindows != nullptr);

    REQUIRE(shownEntries(*toolWindows) ==
            QStringList{"Project", "Notes", "Log"});
}

TEST_CASE("Choosing a Tool Window in the Tool Windows submenu activates it",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const FourToolWindows fixture;
    fixture.manager().hide(NOTES);
    auto* const toolWindows =
        windowSubmenu(fixture.mainWindow(), "Tool Windows");
    REQUIRE(toolWindows != nullptr);
    REQUIRE(shownEntries(*toolWindows).at(2) == "Notes");

    toolWindows->actions().at(2)->trigger();

    REQUIRE(fixture.manager().isVisible(NOTES));
    REQUIRE(fixture.notes->hasFocus());
    REQUIRE(fixture.manager().activeToolWindow() == NOTES);
}
