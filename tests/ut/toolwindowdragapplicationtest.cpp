#include <array>

#include <catch2/catch_test_macros.hpp>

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

using aide::HierarchicalId;
using aide::ToolWindowAnchor;
using aide::ToolWindowDescriptor;
using aide::ToolWindowSplit;
using Feature = aide::ApplicationConfig::Feature;

namespace
{
    constexpr int WINDOW_WIDTH{1000};
    constexpr int WINDOW_HEIGHT{800};
    // How far from a window edge a drag ends when it aims at that edge.
    constexpr int EDGE_DISTANCE{10};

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
            const auto end = title->mapFrom(&mainWindow(), target);

            QTest::mousePress(title, Qt::LeftButton, {},
                              title->rect().center());
            QTest::mouseMove(title, end);
            QTest::mouseRelease(title, Qt::LeftButton, {}, end);
            QCoreApplication::processEvents();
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
    fixture.dragTitleBar(PROJECT,
                         {WINDOW_WIDTH - EDGE_DISTANCE, WINDOW_HEIGHT * 3 / 4});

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
    fixture.dragTitleBar(PROJECT,
                         {WINDOW_WIDTH / 4, WINDOW_HEIGHT - EDGE_DISTANCE});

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
