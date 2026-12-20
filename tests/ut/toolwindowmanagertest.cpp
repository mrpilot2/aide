#include <memory>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <QAction>
#include <QKeySequence>
#include <QPointer>
#include <QSignalSpy>
#include <QUrl>
#include <QWidget>

#include <aide/applicationconfig.hpp>
#include <aide/helptopicid.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/toolwindowdescriptor.hpp>

#include "toolwindowsession.hpp"

using aide::ApplicationConfig;
using aide::HelpTopicId;
using aide::HierarchicalId;
using aide::ToolWindowAnchor;
using aide::ToolWindowDescriptor;
using aide::ToolWindowPlace;
using aide::ToolWindowSplit;
using aide::ToolWindowViewMode;
using aide::core::ToolWindowManager;
using aide::core::ToolWindowStretch;
using aide::test::MockSettings;
using aide::test::ToolWindowSession;

namespace
{
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId PROJECT{HierarchicalId("Test Project")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId STRUCTURE{HierarchicalId("Test Structure")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId LOG{HierarchicalId("Test Log")};

    constexpr ToolWindowPlace LEFT_TOP{.anchor = ToolWindowAnchor::Left,
                                       .split  = ToolWindowSplit::Primary};
    constexpr ToolWindowPlace RIGHT_BOTTOM{.anchor = ToolWindowAnchor::Right,
                                           .split = ToolWindowSplit::Secondary};

    ToolWindowDescriptor project()
    {
        return ToolWindowDescriptor{PROJECT, "Project"};
    }

    // Project and Structure share the place Left Top, Log is at the bottom.
    struct ThreeToolWindows : ToolWindowSession
    {
        ThreeToolWindows()
        {
            manager.registerToolWindow(project(), new QWidget);
            manager.registerToolWindow(
                ToolWindowDescriptor{STRUCTURE, "Structure"}, new QWidget);
            manager.registerToolWindow(
                ToolWindowDescriptor{LOG, "Log"}.setDefaultPlace(
                    ToolWindowAnchor::Bottom, ToolWindowSplit::Primary),
                new QWidget);
        }
    };
} // namespace

TEST_CASE("A factory creates Tool Window content only on first show",
          "[ToolWindowManager]")
{
    ToolWindowSession session;
    int created{0};
    const bool registered =
        session.manager.registerToolWindow(project(), [&created] {
            ++created;
            return new QWidget;
        });
    REQUIRE(registered);
    REQUIRE(created == 0);

    session.manager.show(PROJECT);
    session.manager.hide(PROJECT);
    session.manager.show(PROJECT);

    REQUIRE(created == 1);
    REQUIRE(session.view.contentOf(PROJECT) != nullptr);
    REQUIRE(session.view.isShown(PROJECT));
}

TEST_CASE("A Tool Window ID can be registered only once", "[ToolWindowManager]")
{
    ToolWindowSession session;
    const QPointer<QWidget> second{new QWidget};
    session.manager.registerToolWindow(project(), new QWidget);

    REQUIRE_FALSE(session.manager.registerToolWindow(project(), second));
    REQUIRE(second.isNull());
    REQUIRE(session.manager.toolWindows().size() == 1);
}

TEST_CASE("A Tool Window's activate action is in the Keymap",
          "[ToolWindowManager]")
{
    ToolWindowSession session;
    const QKeySequence shortcut{Qt::ALT | Qt::Key_1};
    session.manager.registerToolWindow(project().setDefaultShortcut(shortcut),
                                       new QWidget);

    const auto& actions = session.registry->actions();
    const auto it = actions.find(ToolWindowManager::activateActionId(PROJECT));

    REQUIRE(it != actions.end());
    REQUIRE(it->second.defaultKeySequences == QList<QKeySequence>{shortcut});
    REQUIRE(it->second.action->text() == "Project");
}

TEST_CASE("The shown Tool Window replaces the one at its place",
          "[ToolWindowManager]")
{
    ThreeToolWindows session;
    session.manager.show(PROJECT);
    session.manager.show(LOG);
    const QSignalSpy hidden(&session.manager,
                            SIGNAL(toolWindowHidden(aide::HierarchicalId)));

    session.manager.show(STRUCTURE);

    REQUIRE(session.view.isShown(STRUCTURE));
    REQUIRE_FALSE(session.view.isShown(PROJECT));
    REQUIRE(session.view.isShown(LOG));
    REQUIRE_FALSE(session.manager.isVisible(PROJECT));
    REQUIRE(hidden.count() == 1);
}

TEST_CASE("Activating shows, focuses and then hides a Tool Window",
          "[ToolWindowManager]")
{
    ThreeToolWindows session;

    session.manager.activate(PROJECT);
    REQUIRE(session.view.isShown(PROJECT));
    REQUIRE(session.view.hasFocus(PROJECT));
    REQUIRE(session.manager.activeToolWindow() == PROJECT);
    REQUIRE(session.view.isHighlighted(PROJECT));

    session.view.userFocusesCentralArea();
    session.manager.activate(PROJECT);
    REQUIRE(session.view.hasFocus(PROJECT));

    session.manager.activate(PROJECT);
    REQUIRE_FALSE(session.view.isShown(PROJECT));
    REQUIRE_FALSE(session.manager.activeToolWindow().has_value());
    REQUIRE_FALSE(session.view.isHighlighted(PROJECT));
}

TEST_CASE("A Tool Window stays active when the central area takes the focus",
          "[ToolWindowManager]")
{
    ThreeToolWindows session;
    session.manager.show(PROJECT);
    session.manager.show(LOG);
    session.view.userFocuses(PROJECT);

    session.view.userFocuses(LOG);
    session.view.userFocusesCentralArea();

    REQUIRE(session.manager.activeToolWindow() == LOG);
}

TEST_CASE("Focusing a Tool Window shows it and never hides it",
          "[ToolWindowManager]")
{
    ThreeToolWindows session;

    session.manager.focus(PROJECT);
    REQUIRE(session.view.isShown(PROJECT));
    REQUIRE(session.view.hasFocus(PROJECT));

    session.manager.focus(PROJECT);
    REQUIRE(session.view.isShown(PROJECT));
    REQUIRE(session.view.hasFocus(PROJECT));
}

TEST_CASE("Clicking a bar button toggles the Tool Window without focus too",
          "[ToolWindowManager]")
{
    ThreeToolWindows session;

    session.view.userClicksBarButton(PROJECT);
    REQUIRE(session.view.isShown(PROJECT));
    REQUIRE(session.view.hasFocus(PROJECT));

    session.view.userFocusesCentralArea();
    session.view.userClicksBarButton(PROJECT);
    REQUIRE_FALSE(session.view.isShown(PROJECT));
}

TEST_CASE("A moved Tool Window keeps the focus and replaces the one there",
          "[ToolWindowManager]")
{
    ThreeToolWindows session;
    session.manager.moveTo(STRUCTURE, RIGHT_BOTTOM);
    session.manager.show(STRUCTURE);
    session.manager.activate(PROJECT);

    session.manager.moveTo(PROJECT, RIGHT_BOTTOM);

    REQUIRE(session.view.placeOf(PROJECT) == RIGHT_BOTTOM);
    REQUIRE(session.view.isShown(PROJECT));
    REQUIRE(session.view.hasFocus(PROJECT));
    REQUIRE_FALSE(session.view.isShown(STRUCTURE));
}

TEST_CASE("Moving a hidden Tool Window keeps it hidden", "[ToolWindowManager]")
{
    ThreeToolWindows session;
    const QSignalSpy moved(&session.manager,
                           SIGNAL(toolWindowMoved(aide::HierarchicalId)));

    session.manager.moveTo(PROJECT, RIGHT_BOTTOM);

    REQUIRE(session.view.placeOf(PROJECT) == RIGHT_BOTTOM);
    REQUIRE_FALSE(session.view.isShown(PROJECT));
    REQUIRE(moved.count() == 1);
}

TEST_CASE("A dropped Tool Window becomes the Active Tool Window",
          "[ToolWindowManager]")
{
    ThreeToolWindows session;
    session.manager.show(PROJECT);

    session.view.userDropsAt(PROJECT, RIGHT_BOTTOM);

    REQUIRE(session.manager.place(PROJECT) == RIGHT_BOTTOM);
    REQUIRE(session.manager.activeToolWindow() == PROJECT);
    REQUIRE(session.view.hasFocus(PROJECT));
}

TEST_CASE("Activating a Tool Window removed from its bar puts it back",
          "[ToolWindowManager]")
{
    ThreeToolWindows session;
    session.manager.show(PROJECT);

    session.view.userRemovesFromBar(PROJECT);
    REQUIRE_FALSE(session.view.isShown(PROJECT));
    REQUIRE_FALSE(session.view.isOnBar(PROJECT));
    REQUIRE(session.manager.isRemovedFromBar(PROJECT));

    session.manager.activate(PROJECT);
    REQUIRE(session.view.isOnBar(PROJECT));
    REQUIRE(session.view.placeOf(PROJECT) == LEFT_TOP);
}

TEST_CASE("Changing the View Mode of a focused Tool Window keeps its focus",
          "[ToolWindowManager]")
{
    ThreeToolWindows session;
    session.manager.activate(PROJECT);

    session.manager.setViewMode(PROJECT, ToolWindowViewMode::Float);

    REQUIRE(session.view.viewModeOf(PROJECT) == ToolWindowViewMode::Float);
    REQUIRE(session.view.hasFocus(PROJECT));
}

TEST_CASE("A Dock Unpinned Tool Window is hidden when it loses the focus",
          "[ToolWindowManager]")
{
    ThreeToolWindows session;
    session.manager.setViewMode(PROJECT, ToolWindowViewMode::DockUnpinned);
    session.manager.activate(PROJECT);

    session.view.userFocusesCentralArea();

    REQUIRE_FALSE(session.manager.isVisible(PROJECT));
    REQUIRE_FALSE(session.view.isShown(PROJECT));
}

TEST_CASE("A Tool Window's place and size survive a restart",
          "[ToolWindowManager]")
{
    constexpr int width{321};
    const auto settings = std::make_shared<MockSettings>();
    {
        ToolWindowSession session{settings};
        session.manager.registerToolWindow(project(), new QWidget);
        session.manager.moveTo(PROJECT, RIGHT_BOTTOM);
        session.manager.show(PROJECT);
        session.view.userResizes(PROJECT, width);
    }

    ToolWindowSession restarted{settings};
    restarted.manager.registerToolWindow(project(), new QWidget);

    REQUIRE(restarted.view.isShown(PROJECT));
    REQUIRE(restarted.view.placeOf(PROJECT) == RIGHT_BOTTOM);
    REQUIRE(restarted.view.toolWindowSize(PROJECT) == width);
}

TEST_CASE("Help is offered only for a Tool Window with an available topic",
          "[ToolWindowManager]")
{
    ApplicationConfig config;
    config.setHelpBaseUrl(QUrl("https://example.com/help"));
    ToolWindowSession session{std::make_shared<MockSettings>(), config};

    session.manager.registerToolWindow(
        project().setHelpTopic(HelpTopicId{"project"}), new QWidget);
    session.manager.registerToolWindow(ToolWindowDescriptor{LOG, "Log"},
                                       new QWidget);

    REQUIRE(session.view.offersHelp(PROJECT));
    REQUIRE_FALSE(session.view.offersHelp(LOG));
}

TEST_CASE("A shown Tool Window can be maximized and stretched",
          "[ToolWindowManager]")
{
    ThreeToolWindows session;
    session.manager.show(PROJECT);

    session.manager.stretch(PROJECT, ToolWindowStretch::Right);
    session.manager.toggleMaximized(PROJECT);
    REQUIRE(session.view.stretchesOf(PROJECT) ==
            std::vector{ToolWindowStretch::Right});
    REQUIRE(session.view.isMaximized(PROJECT));

    session.manager.toggleMaximized(PROJECT);
    REQUIRE_FALSE(session.view.isMaximized(PROJECT));
}

TEST_CASE("Resize in the options menu stretches the Tool Window",
          "[ToolWindowManager]")
{
    ThreeToolWindows session;
    session.manager.show(PROJECT);

    session.view.userStretches(PROJECT, ToolWindowStretch::Left);

    REQUIRE(session.view.stretchesOf(PROJECT) ==
            std::vector{ToolWindowStretch::Left});
}

TEST_CASE("Without a view the Tool Window Manager ignores every command",
          "[ToolWindowManager]")
{
    const ToolWindowSession session;
    ToolWindowManager manager{session.registry, session.logger, nullptr,
                              *session.settings, session.help};

    REQUIRE_FALSE(manager.registerToolWindow(project(), new QWidget));
    manager.focus(PROJECT);
    manager.toggleMaximized(PROJECT);
    manager.stretch(PROJECT, ToolWindowStretch::Left);
    manager.setCommandActions({});

    REQUIRE_FALSE(manager.isVisible(PROJECT));
}
