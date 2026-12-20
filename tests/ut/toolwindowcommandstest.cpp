#include <algorithm>
#include <memory>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <QAction>
#include <QKeySequence>
#include <QList>
#include <QWidget>

#include <aide/aideconstants.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/toolwindowdescriptor.hpp>

#include "toolwindows/toolwindowcommands.hpp"
#include "toolwindowsession.hpp"

using aide::HierarchicalId;
using aide::ToolWindowAnchor;
using aide::ToolWindowDescriptor;
using aide::ToolWindowPlace;
using aide::ToolWindowSplit;
using aide::constants::CONSTANTS;
using aide::core::ToolWindowCommands;
using aide::core::ToolWindowStretch;
using aide::test::ToolWindowSession;
using Shortcuts = QList<QKeySequence>;

namespace
{
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId PROJECT{HierarchicalId("Test Project")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId NOTES{HierarchicalId("Test Notes")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId LOG{HierarchicalId("Test Log")};

    // The Window menu's commands with three visible Tool Windows: Project
    // (Left Top), Notes (Right Top) and Log (Bottom Left).
    struct Commands : ToolWindowSession
    {
        Commands()
        {
            add(PROJECT, ToolWindowAnchor::Left);
            add(NOTES, ToolWindowAnchor::Right);
            add(LOG, ToolWindowAnchor::Bottom);
        }

        void add(const HierarchicalId& id, ToolWindowAnchor anchor)
        {
            manager.registerToolWindow(
                ToolWindowDescriptor{id, "Tool Window"}
                    .setDefaultPlace(anchor, ToolWindowSplit::Primary)
                    .setInitiallyVisible(true),
                new QWidget);
        }

        [[nodiscard]] QAction& action(const HierarchicalId& id) const
        {
            auto* const found = registry->action(id).value_or(nullptr);
            REQUIRE(found != nullptr);
            return *found;
        }

        [[nodiscard]] Shortcuts defaultShortcuts(const HierarchicalId& id) const
        {
            return registry->actions().at(id).defaultKeySequences;
        }

        std::unique_ptr<ToolWindowCommands> commands{
            std::make_unique<ToolWindowCommands>(registry, manager)};
    };
} // namespace

TEST_CASE("Active Tool Window commands are in the Keymap with their shortcuts",
          "[ToolWindowCommands]")
{
    const Commands window;
    const auto& ids = CONSTANTS();

    REQUIRE(window.defaultShortcuts(ids.ACTIVE_TOOL_WINDOW_HIDE) ==
            Shortcuts{QKeySequence(Qt::SHIFT | Qt::Key_Escape)});
    REQUIRE(window.defaultShortcuts(ids.ACTIVE_TOOL_WINDOW_HIDE_ALL) ==
            Shortcuts{QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F12)});
    REQUIRE(window.defaultShortcuts(ids.ACTIVE_TOOL_WINDOW_JUMP_TO_LAST) ==
            Shortcuts{QKeySequence(Qt::Key_F12)});
    REQUIRE(
        window.defaultShortcuts(ids.ACTIVE_TOOL_WINDOW_HIDE_SIDE).isEmpty());
    REQUIRE(
        window.defaultShortcuts(ids.ACTIVE_TOOL_WINDOW_HIDE_BOTTOM).isEmpty());
    REQUIRE(window.defaultShortcuts(ids.ACTIVE_TOOL_WINDOW_MOVE_TO_RIGHT_BOTTOM)
                .isEmpty());
}

TEST_CASE("Hide Active Tool Window needs an Active Tool Window",
          "[ToolWindowCommands]")
{
    Commands window;
    const auto& hide = window.action(CONSTANTS().ACTIVE_TOOL_WINDOW_HIDE);
    REQUIRE_FALSE(hide.isEnabled());

    window.view.userFocuses(PROJECT);

    REQUIRE(hide.isEnabled());
}

TEST_CASE("Hide Side Tool Windows hides the left and right Tool Windows",
          "[ToolWindowCommands]")
{
    const Commands window;
    const auto& ids = CONSTANTS();

    window.action(ids.ACTIVE_TOOL_WINDOW_HIDE_SIDE).trigger();

    REQUIRE_FALSE(window.view.isShown(PROJECT));
    REQUIRE_FALSE(window.view.isShown(NOTES));
    REQUIRE(window.view.isShown(LOG));
    REQUIRE_FALSE(window.action(ids.ACTIVE_TOOL_WINDOW_HIDE_SIDE).isEnabled());
    REQUIRE(window.action(ids.ACTIVE_TOOL_WINDOW_HIDE_BOTTOM).isEnabled());
}

TEST_CASE("Hide Bottom Tool Windows hides the bottom Tool Windows",
          "[ToolWindowCommands]")
{
    const Commands window;
    const auto& ids = CONSTANTS();

    window.action(ids.ACTIVE_TOOL_WINDOW_HIDE_BOTTOM).trigger();

    REQUIRE(window.view.isShown(PROJECT));
    REQUIRE(window.view.isShown(NOTES));
    REQUIRE_FALSE(window.view.isShown(LOG));
    REQUIRE(window.action(ids.ACTIVE_TOOL_WINDOW_HIDE_SIDE).isEnabled());
    REQUIRE_FALSE(
        window.action(ids.ACTIVE_TOOL_WINDOW_HIDE_BOTTOM).isEnabled());
}

TEST_CASE("Hide All Windows hides every Tool Window", "[ToolWindowCommands]")
{
    const Commands window;
    const auto& ids = CONSTANTS();

    window.action(ids.ACTIVE_TOOL_WINDOW_HIDE_ALL).trigger();

    REQUIRE_FALSE(window.view.isShown(PROJECT));
    REQUIRE_FALSE(window.view.isShown(NOTES));
    REQUIRE_FALSE(window.view.isShown(LOG));
    REQUIRE_FALSE(window.action(ids.ACTIVE_TOOL_WINDOW_HIDE_ALL).isEnabled());
}

TEST_CASE("Jump to Last Tool Window focuses the last Active Tool Window",
          "[ToolWindowCommands]")
{
    Commands window;
    auto& jump = window.action(CONSTANTS().ACTIVE_TOOL_WINDOW_JUMP_TO_LAST);
    REQUIRE_FALSE(jump.isEnabled());
    window.view.userFocuses(NOTES);

    SECTION("after the central area took the focus")
    {
        window.view.userFocusesCentralArea();
    }

    SECTION("after it was hidden")
    {
        window.manager.hide(NOTES);
    }

    SECTION("keeping it open if it has the focus already")
    {
        REQUIRE(window.view.isShown(NOTES));
        REQUIRE(window.view.hasFocus(NOTES));
    }

    jump.trigger();

    REQUIRE(window.view.isShown(NOTES));
    REQUIRE(window.view.hasFocus(NOTES));
    REQUIRE(window.manager.activeToolWindow() == NOTES);
}

TEST_CASE("Jump to Last Tool Window is disabled once that one is unregistered",
          "[ToolWindowCommands]")
{
    Commands window;
    window.view.userFocuses(LOG);
    window.view.userFocusesCentralArea();

    window.manager.unregisterToolWindow(LOG);

    REQUIRE_FALSE(
        window.action(CONSTANTS().ACTIVE_TOOL_WINDOW_JUMP_TO_LAST).isEnabled());
}

TEST_CASE("Move To moves the Active Tool Window", "[ToolWindowCommands]")
{
    Commands window;
    const auto& ids = CONSTANTS();
    auto& rightBottom =
        window.action(ids.ACTIVE_TOOL_WINDOW_MOVE_TO_RIGHT_BOTTOM);
    const auto& leftTop =
        window.action(ids.ACTIVE_TOOL_WINDOW_MOVE_TO_LEFT_TOP);
    REQUIRE_FALSE(rightBottom.isEnabled());
    REQUIRE_FALSE(leftTop.isEnabled());
    window.view.userFocuses(PROJECT);
    REQUIRE_FALSE(leftTop.isEnabled());

    rightBottom.trigger();

    REQUIRE(window.view.placeOf(PROJECT) ==
            ToolWindowPlace{.anchor = ToolWindowAnchor::Right,
                            .split  = ToolWindowSplit::Secondary});
    REQUIRE(window.view.isShown(PROJECT));
    REQUIRE_FALSE(rightBottom.isEnabled());
    REQUIRE(leftTop.isEnabled());
}

TEST_CASE("Maximize and Resize act on the Active Tool Window",
          "[ToolWindowCommands]")
{
    Commands window;
    const auto& ids = CONSTANTS();
    window.view.userFocuses(PROJECT);

    window.action(ids.ACTIVE_TOOL_WINDOW_STRETCH_RIGHT).trigger();
    window.action(ids.ACTIVE_TOOL_WINDOW_MAXIMIZE).trigger();

    REQUIRE(window.view.stretchesOf(PROJECT) ==
            std::vector{ToolWindowStretch::Right});
    REQUIRE(window.view.stretchesOf(NOTES).empty());
    REQUIRE(window.view.isMaximized(PROJECT));
}

TEST_CASE("The view knows the commands whose shortcuts it shows",
          "[ToolWindowCommands]")
{
    const Commands window;
    const auto& ids   = CONSTANTS();
    const auto& shown = window.view.commandActions();

    REQUIRE(shown.hideActive == &window.action(ids.ACTIVE_TOOL_WINDOW_HIDE));
    REQUIRE(shown.stretch.at(0) ==
            &window.action(ids.ACTIVE_TOOL_WINDOW_STRETCH_LEFT));
    REQUIRE(shown.stretch.at(1) ==
            &window.action(ids.ACTIVE_TOOL_WINDOW_STRETCH_RIGHT));
    REQUIRE(shown.stretch.at(2) ==
            &window.action(ids.ACTIVE_TOOL_WINDOW_STRETCH_TOP));
    REQUIRE(shown.stretch.at(3) ==
            &window.action(ids.ACTIVE_TOOL_WINDOW_STRETCH_BOTTOM));
}

TEST_CASE("The commands are withdrawn from the view before they go away",
          "[ToolWindowCommands]")
{
    Commands window;
    const auto& shown = window.view.commandActions();

    window.commands.reset();

    REQUIRE(shown.hideActive == nullptr);
    REQUIRE(std::ranges::all_of(
        shown.stretch, [](const auto* action) { return action == nullptr; }));
}
