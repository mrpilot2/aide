#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <optional>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QCoreApplication>
#include <QDockWidget>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMouseEvent>
#include <QPoint>
#include <QSettings>
#include <QSize>
#include <QSplitterHandle>
#include <QString>
#include <QTest>
#include <QTimer>
#include <QVariant>
#include <QWidget>

#include <aide/application.hpp>
#include <aide/applicationconfig.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/logger/loggerfactory.hpp>
#include <aide/logger/qtlogsink.hpp>
#include <aide/toolwindowdescriptor.hpp>
#include <aide/toolwindowmanagerinterface.hpp>

#include "toolwindowtestfixture.hpp"

using aide::HierarchicalId;
using aide::ToolWindowAnchor;
using aide::ToolWindowDescriptor;
using aide::ToolWindowSplit;

namespace
{
    using aide::test::dragHorizontally;
    using aide::test::handleRightOf;
    using aide::test::hasHeight;
    using aide::test::hasWidth;
    using aide::test::removeFromBar;
    using aide::test::StoredSettingsGuard;
    using aide::test::titleBar;

    QVariant storedValue(const char* key)
    {
        return StoredSettingsGuard::openSettings(false)->value(key);
    }

    // One run of an application with Tool Windows on: construct it to start,
    // exit() to close the main window as the user would.
    struct Run : aide::test::ToolWindowTestApplication
    {
        explicit Run(bool toolWindows = true)
            : ToolWindowTestApplication{prepare(toolWindows)}
        {
            app.mainWindow()->setCentralWidget(new QLineEdit("central"));
        }
    };

    constexpr const char* PROJECT_LEVEL{"Test Project"};
    constexpr const char* STRUCTURE_LEVEL{"Test Structure"};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId PROJECT{HierarchicalId(PROJECT_LEVEL)};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId STRUCTURE{HierarchicalId(STRUCTURE_LEVEL)};

    ToolWindowDescriptor project()
    {
        return ToolWindowDescriptor{PROJECT, "Project"};
    }

    ToolWindowDescriptor structure()
    {
        return ToolWindowDescriptor{STRUCTURE, "Structure"};
    }

    // Whether a warning about the stored arrangement was logged after the
    // record numbered @p after.
    bool warnedAboutStoredArrangement(std::uint64_t after)
    {
        const auto records = aide::core::LoggerFactory::logSink().records();
        return std::ranges::any_of(records, [after](const auto& record) {
            return record.sequence > after &&
                   record.level == aide::LogLevel::Warn &&
                   record.message.contains("stored Tool Window arrangement");
        });
    }

    std::uint64_t lastLogSequence()
    {
        const auto records = aide::core::LoggerFactory::logSink().records();
        return records.empty() ? 0 : records.back().sequence;
    }

    // Drags the title bar of @p id with the left mouse button and drops it
    // near the bottom edge, in the left half: Bottom/Primary.
    void dragToBottomPrimary(const QWidget& window, const HierarchicalId& id)
    {
        constexpr int edgeDistance{10};
        constexpr int leftQuarter{4};
        auto* const title = titleBar(window, id);
        REQUIRE(title != nullptr);
        auto* const area = window.findChild<QWidget*>("aide_dockManager");
        REQUIRE(area != nullptr);
        const auto end = title->mapFrom(
            area,
            QPoint{area->width() / leftQuarter, area->height() - edgeDistance});
        aide::test::dragTitleBar(*title, end);
    }

} // namespace

TEST_CASE("Anchor, Split and visibility survive a restart", "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const StoredSettingsGuard guard;
    {
        const Run first;
        first.manager().registerToolWindow(
            project()
                .setDefaultPlace(ToolWindowAnchor::Right,
                                 ToolWindowSplit::Secondary)
                .setInitiallyVisible(true),
            new QLabel("project"));
        first.manager().registerToolWindow(
            structure().setInitiallyVisible(true), new QLabel("structure"));
        first.manager().hide(STRUCTURE);
        first.exit();
    }

    const Run second;
    // Different defaults: the stored arrangement wins over them.
    second.manager().registerToolWindow(project(), new QLabel("project"));
    second.manager().registerToolWindow(structure().setInitiallyVisible(true),
                                        new QLabel("structure"));

    REQUIRE(second.manager().anchor(PROJECT) == ToolWindowAnchor::Right);
    REQUIRE(second.manager().split(PROJECT) == ToolWindowSplit::Secondary);
    REQUIRE(second.manager().isVisible(PROJECT));
    REQUIRE_FALSE(second.manager().isVisible(STRUCTURE));
}

TEST_CASE("A Tool Window's size survives a restart", "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    constexpr int initialWidth{200};
    constexpr int dragDistance{90};
    const StoredSettingsGuard guard;
    int resizedWidth{0};
    {
        const Run first;
        first.showMainWindow();
        auto* const content = new QLabel("project");
        first.manager().registerToolWindow(
            project().setInitiallyVisible(true).setInitialSize(initialWidth),
            content);
        REQUIRE(
            QTest::qWaitFor([&] { return hasWidth(*content, initialWidth); }));
        auto* const handle = handleRightOf(first.mainWindow(), *content);
        REQUIRE(handle != nullptr);

        dragHorizontally(*handle, dragDistance);

        REQUIRE(QTest::qWaitFor(
            [&] { return hasWidth(*content, initialWidth + dragDistance); }));
        resizedWidth = content->width();
        first.exit();
    }

    const Run second;
    second.showMainWindow();
    auto* const content = new QLabel("project");
    second.manager().registerToolWindow(
        project().setInitiallyVisible(true).setInitialSize(initialWidth),
        content);

    REQUIRE(QTest::qWaitFor([&] { return content->width() == resizedWidth; }));
}

namespace
{
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId ACTIVE_TOOL_WINDOW{
        HierarchicalId("Main Menu")("Window")("Active Tool Window")};

    void trigger(const Run& run, const HierarchicalId& id)
    {
        auto* const action =
            run.app.actionRegistry()->action(id).value_or(nullptr);
        REQUIRE(action != nullptr);
        action->trigger();
        QCoreApplication::processEvents();
    }

    // Shows the main window with a visible, focused Project Tool Window of
    // @p width, and returns its content.
    QLineEdit* showFocusedProject(const Run& run, int width)
    {
        run.showMainWindow();
        auto* const content = new QLineEdit("project");
        run.manager().registerToolWindow(
            project().setInitiallyVisible(true).setInitialSize(width), content);
        REQUIRE(QTest::qWaitFor([&] { return hasWidth(*content, width); }));
        content->setFocus();
        return content;
    }
} // namespace

TEST_CASE("A size given with Resize survives a restart", "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    constexpr int initialWidth{200};
    const StoredSettingsGuard guard;
    int resizedWidth{0};
    {
        const Run first;
        auto* const content = showFocusedProject(first, initialWidth);

        trigger(first, ACTIVE_TOOL_WINDOW.addLevel("Resize").addLevel(
                           "Stretch to Right"));

        REQUIRE(content->width() > initialWidth);
        resizedWidth = content->width();
        first.exit();
    }

    const Run second;
    second.showMainWindow();
    auto* const content = new QLineEdit("project");
    second.manager().registerToolWindow(
        project().setInitiallyVisible(true).setInitialSize(initialWidth),
        content);

    REQUIRE(QTest::qWaitFor([&] { return content->width() == resizedWidth; }));
}

TEST_CASE("A maximized Tool Window keeps its previous size after a restart",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    constexpr int initialWidth{200};
    const StoredSettingsGuard guard;
    int previousWidth{0};
    {
        const Run first;
        auto* const content = showFocusedProject(first, initialWidth);
        previousWidth       = content->width();

        trigger(first, ACTIVE_TOOL_WINDOW.addLevel("Maximize Tool Window"));

        REQUIRE(content->width() > 2 * initialWidth);
        first.exit();
    }

    const Run second;
    second.showMainWindow();
    auto* const content = new QLineEdit("project");
    second.manager().registerToolWindow(
        project().setInitiallyVisible(true).setInitialSize(initialWidth),
        content);

    REQUIRE(QTest::qWaitFor([&] { return content->width() == previousWidth; }));
}

TEST_CASE("A Tool Window dragged to another place keeps it after a restart",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    constexpr int windowWidth{1000};
    constexpr int windowHeight{800};
    constexpr int initialWidth{200};
    const StoredSettingsGuard guard;
    int movedHeight{0};
    {
        const Run first;
        first.mainWindow().resize(windowWidth, windowHeight);
        first.showMainWindow();
        auto* const content = new QLabel("project");
        first.manager().registerToolWindow(
            project().setInitiallyVisible(true).setInitialSize(initialWidth),
            content);
        REQUIRE(
            QTest::qWaitFor([&] { return hasWidth(*content, initialWidth); }));

        dragToBottomPrimary(first.mainWindow(), PROJECT);

        REQUIRE(first.manager().anchor(PROJECT) == ToolWindowAnchor::Bottom);
        QCoreApplication::processEvents();
        movedHeight = content->height();
        first.exit();
    }

    const Run second;
    second.showMainWindow();
    auto* const content = new QLabel("project");
    // The defaults still say Left with a width.
    second.manager().registerToolWindow(
        project().setInitiallyVisible(true).setInitialSize(initialWidth),
        content);

    REQUIRE(second.manager().anchor(PROJECT) == ToolWindowAnchor::Bottom);
    REQUIRE(second.manager().split(PROJECT) == ToolWindowSplit::Primary);
    REQUIRE(second.manager().isVisible(PROJECT));
    // The height it had at Bottom, not the width it had at Left.
    REQUIRE(QTest::qWaitFor([&] { return hasHeight(*content, movedHeight); }));
}

TEST_CASE("A Tool Window removed from its bar stays removed after a restart",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const StoredSettingsGuard guard;
    {
        const Run first;
        first.manager().registerToolWindow(project().setInitiallyVisible(true),
                                           new QLabel("project"));
        first.manager().registerToolWindow(structure(),
                                           new QLabel("structure"));
        first.showMainWindow();
        removeFromBar(first.mainWindow(), PROJECT);
        REQUIRE(first.manager().isRemovedFromBar(PROJECT));
        first.exit();
    }

    const Run second;
    second.showMainWindow();
    second.manager().registerToolWindow(project(), new QLabel("project"));
    second.manager().registerToolWindow(structure(), new QLabel("structure"));

    REQUIRE(second.manager().isRemovedFromBar(PROJECT));
    REQUIRE_FALSE(second.manager().isRemovedFromBar(STRUCTURE));
    REQUIRE(second.mainWindow().findChild<QWidget*>(
                "aide_toolWindowBarButton/Test Project") != nullptr);
    REQUIRE_FALSE(
        second.mainWindow()
            .findChild<QWidget*>("aide_toolWindowBarButton/Test Project")
            ->isVisible());
}

TEST_CASE("A Tool Window's View Mode survives a restart", "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    using ViewMode = aide::ToolWindowViewMode;
    const auto mode =
        GENERATE(ViewMode::DockUnpinned, ViewMode::Float, ViewMode::Window);
    const StoredSettingsGuard guard;
    {
        const Run first;
        first.manager().registerToolWindow(project().setInitiallyVisible(true),
                                           new QLabel("project"));
        first.manager().registerToolWindow(structure(),
                                           new QLabel("structure"));
        first.showMainWindow();
        first.manager().setViewMode(PROJECT, mode);
        first.exit();
    }

    const Run second;
    second.showMainWindow();
    second.manager().registerToolWindow(project(), new QLabel("project"));
    second.manager().registerToolWindow(structure(), new QLabel("structure"));

    REQUIRE(second.manager().viewMode(PROJECT) == mode);
    REQUIRE(second.manager().viewMode(STRUCTURE) == ViewMode::DockPinned);
}

TEST_CASE("Unusable stored data starts with the Default arrangement",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const auto* const stored = GENERATE(
        "not an arrangement",
        R"({"version": 999, "toolWindows": {"Test Project": {"anchor":)"
        R"( "right", "split": "secondary", "visible": false}}})");
    const StoredSettingsGuard guard;
    StoredSettingsGuard::store("State/ToolWindows", QByteArray(stored));
    const auto before = lastLogSequence();

    const Run run;
    run.manager().registerToolWindow(project().setInitiallyVisible(true),
                                     new QLabel("project"));

    REQUIRE(run.manager().anchor(PROJECT) == ToolWindowAnchor::Left);
    REQUIRE(run.manager().split(PROJECT) == ToolWindowSplit::Primary);
    REQUIRE(run.manager().isVisible(PROJECT));
    REQUIRE(warnedAboutStoredArrangement(before));
}

TEST_CASE("A Tool Window not registered in a session keeps its placement",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const StoredSettingsGuard guard;
    {
        const Run first;
        first.manager().registerToolWindow(
            project()
                .setDefaultPlace(ToolWindowAnchor::Bottom,
                                 ToolWindowSplit::Secondary)
                .setInitiallyVisible(true),
            new QLabel("project"));
        first.exit();
    }
    {
        // A session without the Tool Window, e.g. its plugin is disabled.
        const Run second;
        second.manager().registerToolWindow(structure(),
                                            new QLabel("structure"));
        second.exit();
    }

    const Run third;
    // Registered late, after startup.
    third.showMainWindow();
    third.manager().registerToolWindow(project(), new QLabel("project"));

    REQUIRE(third.manager().anchor(PROJECT) == ToolWindowAnchor::Bottom);
    REQUIRE(third.manager().split(PROJECT) == ToolWindowSplit::Secondary);
    REQUIRE(third.manager().isVisible(PROJECT));
}

TEST_CASE("Without Tool Windows the main window state survives a restart",
          "[Application]")
{
    const StoredSettingsGuard guard;
    const QString dockName{"client dock"};
    {
        const Run first{false};
        auto* const dock = new QDockWidget("Client");
        dock->setObjectName(dockName);
        first.mainWindow().addDockWidget(Qt::RightDockWidgetArea, dock);
        first.showMainWindow();
        first.exit();
    }

    const Run second{false};
    auto* const dock = new QDockWidget("Client");
    dock->setObjectName(dockName);
    // A dock widget created after the start gets its stored place this way.
    REQUIRE(second.mainWindow().restoreDockWidget(dock));

    REQUIRE(second.mainWindow().dockWidgetArea(dock) ==
            Qt::RightDockWidgetArea);
}

TEST_CASE("The arrangement is saved shortly after a change, without an exit",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const StoredSettingsGuard guard;
    const Run run;
    run.manager().registerToolWindow(project(), new QLabel("project"));
    REQUIRE(QTest::qWaitFor(
        [] { return storedValue("State/ToolWindows").isValid(); }));
    const auto beforeShow = storedValue("State/ToolWindows");

    run.manager().show(PROJECT);

    REQUIRE(QTest::qWaitFor([&beforeShow] {
        return storedValue("State/ToolWindows") != beforeShow;
    }));
}

TEST_CASE("The main window geometry is saved shortly after a change",
          "[Application]")
{
    constexpr QSize resized{640, 480};
    const StoredSettingsGuard guard;
    const Run run;
    run.showMainWindow();

    run.mainWindow().resize(resized);

    REQUIRE(QTest::qWaitFor([&run] {
        return storedValue("Geometry/MainWindow").toByteArray() ==
               run.mainWindow().saveGeometry();
    }));
}
