#include <array>

#include <catch2/catch_test_macros.hpp>

#include <QAbstractButton>
#include <QCoreApplication>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QSignalSpy>
#include <QTest>

#include <aide/application.hpp>
#include <aide/applicationconfig.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/toolwindowdescriptor.hpp>
#include <aide/toolwindowmanagerinterface.hpp>

using aide::HierarchicalId;
using aide::ToolWindowAnchor;
using aide::ToolWindowDescriptor;
using aide::ToolWindowSplit;
using Feature = aide::ApplicationConfig::Feature;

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
    struct DraggableProject
    {
        static aide::ApplicationConfig prepare()
        {
            aide::Application::disableLoggingToConsole();
            aide::Application::setApplicationName("aide_test");
            aide::Application::setOrganizationName("aide_company");
            return aide::ApplicationConfig{}.setEnabled(Feature::ToolWindows,
                                                        true);
        }

        DraggableProject()
        {
            mainWindow().setCentralWidget(central);
            mainWindow().resize(WINDOW_WIDTH, WINDOW_HEIGHT);
            manager().registerToolWindow(
                ToolWindowDescriptor{PROJECT, "Project"}.setInitiallyVisible(
                    true),
                projectContent);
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

        [[nodiscard]] QWidget* titleBar(const HierarchicalId& id) const
        {
            const auto name =
                QString("aide_toolWindowTitleBar/%1").arg(id.name().c_str());
            for (auto* widget : mainWindow().findChildren<QWidget*>(name)) {
                if (widget->isVisible()) { return widget; }
            }
            return nullptr;
        }

        // Drags the title bar of @p id with the left mouse button and drops
        // it at @p target, in main window coordinates.
        void dragTitleBar(const HierarchicalId& id, QPoint target) const
        {
            auto* const title = titleBar(id);
            REQUIRE(title != nullptr);
            drag(*title, target);
        }

        // Drags @p handle with @p button and drops it at @p target, in main
        // window coordinates.
        void drag(QWidget& handle, QPoint target,
                  Qt::MouseButton button = Qt::LeftButton) const
        {
            const auto end = handle.mapFrom(&mainWindow(), target);
            QTest::mousePress(&handle, button, {}, handle.rect().center());
            QTest::mouseMove(&handle, end);
            QTest::mouseRelease(&handle, button, {}, end);
            QCoreApplication::processEvents();
        }

        // The overlay highlighting the place a drag aims at.
        [[nodiscard]] QWidget* dropOverlay() const
        {
            return mainWindow().findChild<QWidget*>(
                "aide_toolWindowDropOverlay");
        }

        // Whether the drop overlay paints anything at @p point, in main
        // window coordinates.
        [[nodiscard]] bool isHighlighted(QPoint point) const
        {
            auto* const overlay = dropOverlay();
            REQUIRE(overlay != nullptr);
            const auto image = overlay->grab().toImage();
            const auto pixel = overlay->mapFrom(&mainWindow(), point) *
                               image.devicePixelRatio();
            return image.pixelColor(pixel).alpha() > 0;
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

        // Moves a drag of @p handle, already pressed, to @p target, in main
        // window coordinates; true if the overlay is shown and highlights
        // @p target but not the central widget.
        [[nodiscard]] bool aimHighlightsOnlyTarget(QWidget& handle,
                                                   QPoint target) const
        {
            QTest::mouseMove(&handle, handle.mapFrom(&mainWindow(), target));
            const auto centralCenter = rect(*central).center();
            return dropOverlay()->isVisible() && isHighlighted(target) &&
                   !isHighlighted(centralCenter);
        }

        // The point EDGE_DISTANCE inside the left edge of the docking
        // area, at @p fraction of its height.
        [[nodiscard]] QPoint onLeftEdge(double fraction) const
        {
            const auto area = dockingArea();
            return {area.left() + EDGE_DISTANCE,
                    area.top() + static_cast<int>(area.height() * fraction)};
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

        int numberOfArgs{1};
        // NOLINTNEXTLINE
        std::array<char*, 1> appName{{const_cast<char*>("aide_test")}};
        aide::Application app{numberOfArgs, appName.data(), prepare()};
        QLineEdit* central{new QLineEdit("central content")};
        QLineEdit* projectContent{new QLineEdit("project")};
    };
} // namespace

TEST_CASE("Dragging a Tool Window's title bar moves it to another place",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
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
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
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
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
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
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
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

TEST_CASE("While a Tool Window is dragged, the place it aims at is highlighted",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const DraggableProject fixture;
    fixture.showMainWindow();
    auto* const title = fixture.titleBar(PROJECT);
    REQUIRE(title != nullptr);
    const auto area = fixture.dockingArea();
    // The bottom right corner is nearer the bottom edge than the right one.
    const QPoint corner{area.right() - (2 * EDGE_DISTANCE),
                        area.bottom() - EDGE_DISTANCE};
    const std::array targets{
        fixture.onLeftEdge(LEFT_HALF),
        fixture.onLeftEdge(LOWER_HALF),
        fixture.onRightEdge(LEFT_HALF),
        fixture.onRightEdge(LOWER_HALF),
        fixture.onBottomEdge(LEFT_HALF),
        fixture.onBottomEdge(LOWER_HALF),
        corner,
    };

    QTest::mousePress(title, Qt::LeftButton, {}, title->rect().center());
    for (const auto& target : targets) {
        CHECK(fixture.aimHighlightsOnlyTarget(*title, target));
    }
    QTest::mouseRelease(title, Qt::LeftButton, {},
                        title->mapFrom(&fixture.mainWindow(), corner));
}

TEST_CASE("Over the central area a drag highlights nothing", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const DraggableProject fixture;
    fixture.showMainWindow();
    auto* const title = fixture.titleBar(PROJECT);
    REQUIRE(title != nullptr);
    const auto centralCenter = fixture.rect(*fixture.central).center();
    const auto end = title->mapFrom(&fixture.mainWindow(), centralCenter);

    QTest::mousePress(title, Qt::LeftButton, {}, title->rect().center());
    QTest::mouseMove(title, end);
    REQUIRE(fixture.dropOverlay()->isVisible());
    REQUIRE_FALSE(fixture.isHighlighted(fixture.onLeftEdge(LEFT_HALF)));
    REQUIRE_FALSE(fixture.isHighlighted(centralCenter));
    QTest::mouseRelease(title, Qt::LeftButton, {}, end);
    QCoreApplication::processEvents();

    REQUIRE_FALSE(fixture.dropOverlay()->isVisible());
    REQUIRE(fixture.manager().anchor(PROJECT) == ToolWindowAnchor::Left);
}

TEST_CASE("Only the left mouse button drags a Tool Window", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const DraggableProject fixture;
    fixture.showMainWindow();
    auto* const title = fixture.titleBar(PROJECT);
    REQUIRE(title != nullptr);

    fixture.drag(*title, fixture.onRightEdge(LOWER_HALF), Qt::RightButton);

    REQUIRE_FALSE(fixture.dropOverlay()->isVisible());
    REQUIRE(fixture.manager().anchor(PROJECT) == ToolWindowAnchor::Left);
    REQUIRE(fixture.manager().split(PROJECT) == ToolWindowSplit::Primary);
}

TEST_CASE("Double-clicking a Tool Window's title bar keeps it docked",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const DraggableProject fixture;
    fixture.showMainWindow();
    auto* const title = fixture.titleBar(PROJECT);
    REQUIRE(title != nullptr);

    QTest::mouseDClick(title, Qt::LeftButton, {}, title->rect().center());
    QCoreApplication::processEvents();

    REQUIRE(fixture.manager().isVisible(PROJECT));
    REQUIRE(fixture.manager().anchor(PROJECT) == ToolWindowAnchor::Left);
    REQUIRE(fixture.projectContent->window() == &fixture.mainWindow());
}

TEST_CASE("Dragging the free space of a title bar moves its Tool Window",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const DraggableProject fixture;
    fixture.showMainWindow();
    QWidget* areaTitleBar = fixture.titleBar(PROJECT);
    while (areaTitleBar != nullptr &&
           !areaTitleBar->inherits("ads::CDockAreaTitleBar")) {
        areaTitleBar = areaTitleBar->parentWidget();
    }
    REQUIRE(areaTitleBar != nullptr);

    fixture.drag(*areaTitleBar, fixture.onRightEdge(LEFT_HALF));

    REQUIRE(fixture.manager().anchor(PROJECT) == ToolWindowAnchor::Right);
    REQUIRE(fixture.manager().split(PROJECT) == ToolWindowSplit::Primary);
    REQUIRE(fixture.manager().isVisible(PROJECT));
}

TEST_CASE("Dropping a Tool Window onto the active one makes it active instead",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const DraggableProject fixture;
    auto* const logContent = new QLineEdit("log");
    fixture.manager().registerToolWindow(
        ToolWindowDescriptor{LOG, "Log"}
            .setDefaultPlace(ToolWindowAnchor::Bottom, ToolWindowSplit::Primary)
            .setInitiallyVisible(true),
        logContent);
    fixture.showMainWindow();
    logContent->setFocus();
    QCoreApplication::processEvents();
    REQUIRE(fixture.manager().activeToolWindow() == LOG);
    const QSignalSpy activeChanged(&fixture.manager(),
                                   SIGNAL(activeToolWindowChanged()));

    fixture.dragTitleBar(PROJECT, fixture.onBottomEdge(LEFT_HALF));

    REQUIRE_FALSE(fixture.manager().isVisible(LOG));
    REQUIRE(fixture.manager().activeToolWindow() == PROJECT);
    REQUIRE(activeChanged.count() >= 1);
}
