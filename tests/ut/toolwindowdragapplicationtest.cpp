#include <array>

#include <catch2/catch_test_macros.hpp>

#include <QAbstractButton>
#include <QCoreApplication>
#include <QLabel>
#include <QLineEdit>
#include <QSignalSpy>
#include <QTest>

#include <aide/application.hpp>
#include <aide/applicationconfig.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/toolwindowdescriptor.hpp>
#include <aide/toolwindowmanagerinterface.hpp>

#include "toolwindowtestfixture.hpp"

using aide::HierarchicalId;
using aide::ToolWindowAnchor;
using aide::ToolWindowDescriptor;
using aide::ToolWindowSplit;

namespace
{
    constexpr int WINDOW_WIDTH{1000};
    constexpr int WINDOW_HEIGHT{800};
    // How far from a docking area edge a drag ends when it aims at that
    // edge.
    constexpr int EDGE_DISTANCE{10};
    // Where along an edge a drag aims at its first or second Split.
    constexpr double LEFT_HALF{0.25};
    constexpr double LOWER_HALF{0.75};

    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId PROJECT{"Test Project"};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId LOG{"Test Log"};

    // A shown main window of a fixed size with Tool Windows on, a central
    // widget and a visible Project Tool Window at Left/Primary.
    struct DraggableProject : aide::test::ToolWindowTestApplication
    {
        DraggableProject()
        {
            mainWindow().setCentralWidget(central);
            mainWindow().resize(WINDOW_WIDTH, WINDOW_HEIGHT);
            manager().registerToolWindow(
                ToolWindowDescriptor{PROJECT, "Project"}.setInitiallyVisible(
                    true),
                projectContent);
        }

        // Drags the title bar of @p id with the left mouse button and drops
        // it at @p target, in main window coordinates.
        void dragTitleBar(const HierarchicalId& id, QPoint target) const
        {
            auto* const title = aide::test::titleBar(mainWindow(), id);
            REQUIRE(title != nullptr);
            aide::test::dragTitleBar(*title,
                                     title->mapFrom(&mainWindow(), target));
        }

        // The docking area inside the Tool Window Bars, in main window
        // coordinates.
        [[nodiscard]] QRect dockingArea() const
        {
            auto* const area =
                mainWindow().findChild<QWidget*>("aide_dockManager");
            REQUIRE(area != nullptr);
            return rect(*area);
        }

        // The point EDGE_DISTANCE inside the right edge of the docking
        // area, at @p fraction of its height.
        [[nodiscard]] QPoint onRightEdge(double fraction) const
        {
            const auto area = dockingArea();
            return {area.right() - EDGE_DISTANCE,
                    area.top() + static_cast<int>(area.height() * fraction)};
        }

        // The point EDGE_DISTANCE inside the bottom edge of the docking
        // area, at @p fraction of its width.
        [[nodiscard]] QPoint onBottomEdge(double fraction) const
        {
            const auto area = dockingArea();
            return {area.left() + static_cast<int>(area.width() * fraction),
                    area.bottom() - EDGE_DISTANCE};
        }

        [[nodiscard]] QAbstractButton* barButton(const HierarchicalId& id) const
        {
            return mainWindow().findChild<QAbstractButton*>(
                QString("aide_toolWindowBarButton/%1").arg(id.name().c_str()));
        }

        // The Tool Window Bar the button of @p id sits on.
        [[nodiscard]] QString barOf(const HierarchicalId& id) const
        {
            const auto* const button = barButton(id);
            if (button == nullptr) { return {}; }
            for (auto* parent = button->parentWidget(); parent != nullptr;
                 parent       = parent->parentWidget()) {
                if (parent->objectName().startsWith("aide_toolWindowBar/")) {
                    return parent->objectName();
                }
            }
            return {};
        }

        [[nodiscard]] QRect rect(const QWidget& widget) const
        {
            return {widget.mapTo(&mainWindow(), QPoint{0, 0}), widget.size()};
        }

        QLineEdit* central{new QLineEdit("central content")};
        QLineEdit* projectContent{new QLineEdit("project")};
    };
} // namespace

TEST_CASE("Dragging a Tool Window's title bar moves it to another place",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const DraggableProject fixture;
    fixture.showMainWindow();

    // The lower half of the right edge is Right/Secondary.
    fixture.dragTitleBar(PROJECT, fixture.onRightEdge(LOWER_HALF));

    REQUIRE(fixture.manager().anchor(PROJECT) == ToolWindowAnchor::Right);
    REQUIRE(fixture.manager().split(PROJECT) == ToolWindowSplit::Secondary);
    REQUIRE(fixture.manager().isVisible(PROJECT));
    REQUIRE(fixture.manager().activeToolWindow() == PROJECT);
    REQUIRE(fixture.rect(*fixture.projectContent).left() >
            fixture.rect(*fixture.central).right());
}

TEST_CASE("Dropping a Tool Window hides the one visible at that place",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const DraggableProject fixture;
    auto* const logContent = new QLabel("log");
    fixture.manager().registerToolWindow(
        ToolWindowDescriptor{LOG, "Log"}
            .setDefaultPlace(ToolWindowAnchor::Bottom, ToolWindowSplit::Primary)
            .setInitiallyVisible(true),
        logContent);
    fixture.showMainWindow();
    const QSignalSpy hidden(&fixture.manager(),
                            SIGNAL(toolWindowHidden(aide::HierarchicalId)));

    // The left half of the bottom edge is Bottom/Primary.
    fixture.dragTitleBar(PROJECT, fixture.onBottomEdge(LEFT_HALF));

    REQUIRE(fixture.manager().anchor(PROJECT) == ToolWindowAnchor::Bottom);
    REQUIRE(fixture.manager().split(PROJECT) == ToolWindowSplit::Primary);
    REQUIRE(fixture.manager().isVisible(PROJECT));
    REQUIRE_FALSE(fixture.manager().isVisible(LOG));
    REQUIRE_FALSE(logContent->isVisible());
    REQUIRE(hidden.count() == 1);
    REQUIRE(fixture.rect(*fixture.projectContent).top() >
            fixture.rect(*fixture.central).bottom());
}

TEST_CASE("A Tool Window dropped outside the six places stays where it was",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const DraggableProject fixture;
    fixture.showMainWindow();
    const QSignalSpy hidden(&fixture.manager(),
                            SIGNAL(toolWindowHidden(aide::HierarchicalId)));
    const auto centralRect = fixture.rect(*fixture.central);

    // The central area, then the top edge, which has no place.
    fixture.dragTitleBar(PROJECT, centralRect.center());
    fixture.dragTitleBar(PROJECT,
                         {centralRect.center().x(), centralRect.top()});

    REQUIRE(fixture.manager().anchor(PROJECT) == ToolWindowAnchor::Left);
    REQUIRE(fixture.manager().split(PROJECT) == ToolWindowSplit::Primary);
    REQUIRE(fixture.manager().isVisible(PROJECT));
    REQUIRE(hidden.count() == 0);
    REQUIRE(fixture.rect(*fixture.projectContent).right() < centralRect.left());
}

TEST_CASE("A dropped Tool Window's bar button moves to its new place",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const DraggableProject fixture;
    const HierarchicalId notifications{"Test Notifications"};
    fixture.manager().registerToolWindow(
        ToolWindowDescriptor{notifications, "Notifications"}.setDefaultPlace(
            ToolWindowAnchor::Right, ToolWindowSplit::Primary),
        new QLabel("notifications"));
    fixture.showMainWindow();
    REQUIRE(fixture.barOf(PROJECT) == "aide_toolWindowBar/Left");

    fixture.dragTitleBar(PROJECT, fixture.onRightEdge(LOWER_HALF));

    REQUIRE(fixture.barOf(PROJECT) == "aide_toolWindowBar/Right");
    REQUIRE(fixture.barButton(PROJECT) != nullptr);
    REQUIRE(fixture.barButton(notifications) != nullptr);
    REQUIRE(fixture.barButton(PROJECT)->isChecked());
    // Right/Secondary: below the separator, under Right/Primary's button.
    const auto* const rightBar =
        fixture.mainWindow().findChild<QWidget*>("aide_toolWindowBar/Right");
    REQUIRE(rightBar != nullptr);
    const auto* const rightSeparator =
        rightBar->findChild<QWidget*>("aide_toolWindowBarSeparator");
    REQUIRE(rightSeparator != nullptr);
    REQUIRE(rightSeparator->isVisible());
    REQUIRE(fixture.rect(*fixture.barButton(notifications)).bottom() <
            fixture.rect(*rightSeparator).top());
    REQUIRE(fixture.rect(*rightSeparator).bottom() <
            fixture.rect(*fixture.barButton(PROJECT)).top());
}
