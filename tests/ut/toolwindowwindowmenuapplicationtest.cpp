#include <array>

#include <catch2/catch_test_macros.hpp>

#include <QAction>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QStringList>
#include <QTest>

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
    using aide::test::entries;
    using aide::test::submenu;
    using aide::test::windowMenu;

    // An Application with Tool Windows switched by @p toolWindows and a
    // focusable central widget.
    struct WindowMenuApplication : aide::test::ToolWindowTestApplication
    {
        explicit WindowMenuApplication(bool toolWindows = true)
            : ToolWindowTestApplication{prepare(toolWindows)}
        {
            app.mainWindow()->setCentralWidget(central);
        }

        [[nodiscard]] QStringList menuBarTitles() const
        {
            QStringList titles;
            for (const auto* action : mainWindow().menuBar()->actions()) {
                titles << action->text();
            }
            return titles;
        }

        QLineEdit* central{new QLineEdit("central content")};
    };
} // namespace

TEST_CASE("The Window menu sits between View and Help with Tool Windows on",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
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
    const HierarchicalId JUMP_TO_LAST{
        ACTIVE_TOOL_WINDOW.addLevel("Jump to Last Tool Window")};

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
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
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
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const FourToolWindows fixture;
    fixture.notes->setFocus();

    fixture.trigger(HIDE_ACTIVE);

    REQUIRE(fixture.visibleToolWindows() ==
            QStringList{name(PROJECT), name(STRUCTURE), name(LOG)});
    REQUIRE(fixture.central->hasFocus());
    REQUIRE_FALSE(fixture.manager().activeToolWindow().has_value());
    REQUIRE_FALSE(fixture.action(HIDE_ACTIVE)->isEnabled());
}

TEST_CASE(
    "Jump to Last Tool Window focuses it after the central area took "
    "focus",
    "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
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
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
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
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const FourToolWindows fixture;
    fixture.notes->setFocus();

    fixture.trigger(JUMP_TO_LAST);

    REQUIRE(fixture.manager().isVisible(NOTES));
    REQUIRE(fixture.notes->hasFocus());
}

TEST_CASE("The Tool Windows submenu lists every registered Tool Window",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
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
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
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
