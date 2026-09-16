#include <array>
#include <cstdlib>
#include <map>
#include <memory>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <QAbstractButton>
#include <QApplication>
#include <QCoreApplication>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMouseEvent>
#include <QPoint>
#include <QSettings>
#include <QSplitterHandle>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QTimer>
#include <QVariant>
#include <QWidget>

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

namespace
{
    using aide::test::dragHorizontally;
    using aide::test::handleRightOf;
    using aide::test::hasWidth;
    using aide::test::removeFromBar;
    using aide::test::StoredSettingsGuard;

    // One run of an application with Tool Windows on.
    struct Run : aide::test::ToolWindowTestApplication
    {
        Run() { app.mainWindow()->setCentralWidget(new QLineEdit("central")); }
    };

    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId PROJECT{HierarchicalId("Test Project")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId STRUCTURE{HierarchicalId("Test Structure")};

    ToolWindowDescriptor project()
    {
        return ToolWindowDescriptor{PROJECT, "Project"};
    }

    ToolWindowDescriptor structure()
    {
        return ToolWindowDescriptor{STRUCTURE, "Structure"};
    }
} // namespace

TEST_CASE("Saving the current layout as new lists it under its name",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const StoredSettingsGuard guard;
    const Run run;
    run.manager().registerToolWindow(project(), new QLabel("project"));

    REQUIRE(run.manager().saveLayoutAs("Debugging"));
    REQUIRE(run.manager().saveLayoutAs("Reviewing"));

    REQUIRE(run.manager().layouts() == QStringList{"Debugging", "Reviewing"});
}

TEST_CASE("Saving a layout refuses an empty or taken name", "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const StoredSettingsGuard guard;
    const Run run;
    REQUIRE(run.manager().saveLayoutAs(" Debugging "));

    REQUIRE_FALSE(run.manager().saveLayoutAs(""));
    REQUIRE_FALSE(run.manager().saveLayoutAs("   "));
    REQUIRE_FALSE(run.manager().saveLayoutAs("Debugging"));
    REQUIRE_FALSE(run.manager().saveLayoutAs("  Debugging"));

    REQUIRE(run.manager().layouts() == QStringList{"Debugging"});
}

namespace
{
} // namespace

TEST_CASE(
    "Applying a layout restores Anchors, Splits, visibility and removed "
    "state",
    "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const StoredSettingsGuard guard;
    const Run run;
    auto& manager = run.manager();
    manager.registerToolWindow(project().setInitiallyVisible(true),
                               new QLabel("project"));
    manager.registerToolWindow(
        structure()
            .setDefaultPlace(ToolWindowAnchor::Bottom, ToolWindowSplit::Primary)
            .setInitiallyVisible(true),
        new QLabel("structure"));
    run.showMainWindow();
    removeFromBar(run.mainWindow(), STRUCTURE);
    REQUIRE(manager.saveLayoutAs("Saved"));

    manager.moveTo(PROJECT, ToolWindowAnchor::Right,
                   ToolWindowSplit::Secondary);
    manager.hide(PROJECT);
    manager.activate(STRUCTURE);
    manager.moveTo(STRUCTURE, ToolWindowAnchor::Left,
                   ToolWindowSplit::Secondary);

    REQUIRE(manager.applyLayout("Saved"));

    REQUIRE(manager.anchor(PROJECT) == ToolWindowAnchor::Left);
    REQUIRE(manager.split(PROJECT) == ToolWindowSplit::Primary);
    REQUIRE(manager.isVisible(PROJECT));
    REQUIRE_FALSE(manager.isRemovedFromBar(PROJECT));
    REQUIRE(manager.anchor(STRUCTURE) == ToolWindowAnchor::Bottom);
    REQUIRE(manager.split(STRUCTURE) == ToolWindowSplit::Primary);
    REQUIRE_FALSE(manager.isVisible(STRUCTURE));
    REQUIRE(manager.isRemovedFromBar(STRUCTURE));
    REQUIRE(manager.appliedLayout() == "Saved");
}

TEST_CASE("Applying a layout that doesn't exist changes nothing",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const StoredSettingsGuard guard;
    const Run run;
    run.manager().registerToolWindow(project().setInitiallyVisible(true),
                                     new QLabel("project"));

    REQUIRE_FALSE(run.manager().applyLayout("Missing"));

    REQUIRE(run.manager().isVisible(PROJECT));
    REQUIRE_FALSE(run.manager().appliedLayout().has_value());
}

namespace
{
} // namespace

TEST_CASE("Applying a layout restores the View Modes", "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    using ViewMode = aide::ToolWindowViewMode;
    const auto mode =
        GENERATE(ViewMode::DockUnpinned, ViewMode::Float, ViewMode::Window);
    const StoredSettingsGuard guard;
    const Run run;
    run.showMainWindow();
    auto* const content = new QLabel("project");
    run.manager().registerToolWindow(project().setInitiallyVisible(true),
                                     content);
    run.manager().setViewMode(PROJECT, mode);
    REQUIRE(run.manager().saveLayoutAs("Floating"));
    run.manager().setViewMode(PROJECT, ViewMode::DockPinned);

    REQUIRE(run.manager().applyLayout("Floating"));

    REQUIRE(run.manager().viewMode(PROJECT) == mode);
    REQUIRE(run.manager().isVisible(PROJECT));
    REQUIRE(content->isVisible());

    run.manager().applyDefaultLayout();

    REQUIRE(run.manager().viewMode(PROJECT) == ViewMode::DockPinned);
    REQUIRE(content->window() == &run.mainWindow());
}

TEST_CASE("Applying a layout restores the sizes", "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    constexpr int initialWidth{200};
    constexpr int dragDistance{90};
    const StoredSettingsGuard guard;
    const Run run;
    run.showMainWindow();
    auto* const content = new QLabel("project");
    run.manager().registerToolWindow(
        project().setInitiallyVisible(true).setInitialSize(initialWidth),
        content);
    REQUIRE(QTest::qWaitFor([&] { return hasWidth(*content, initialWidth); }));
    const int savedWidth = content->width();
    REQUIRE(run.manager().saveLayoutAs("Narrow"));
    auto* const handle = handleRightOf(run.mainWindow(), *content);
    REQUIRE(handle != nullptr);
    dragHorizontally(*handle, dragDistance);
    REQUIRE(QTest::qWaitFor(
        [&] { return hasWidth(*content, initialWidth + dragDistance); }));

    REQUIRE(run.manager().applyLayout("Narrow"));

    REQUIRE(QTest::qWaitFor([&] { return content->width() == savedWidth; }));
}

TEST_CASE("Default restores the registration defaults", "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const StoredSettingsGuard guard;
    const Run run;
    auto& manager = run.manager();
    manager.registerToolWindow(project().setInitiallyVisible(true),
                               new QLabel("project"));
    manager.registerToolWindow(
        structure().setDefaultPlace(ToolWindowAnchor::Right,
                                    ToolWindowSplit::Primary),
        new QLabel("structure"));
    REQUIRE(manager.saveLayoutAs("Saved"));
    REQUIRE(manager.applyLayout("Saved"));
    manager.moveTo(PROJECT, ToolWindowAnchor::Bottom,
                   ToolWindowSplit::Secondary);
    manager.hide(PROJECT);
    manager.show(STRUCTURE);
    manager.moveTo(STRUCTURE, ToolWindowAnchor::Left, ToolWindowSplit::Primary);

    manager.applyDefaultLayout();

    REQUIRE(manager.anchor(PROJECT) == ToolWindowAnchor::Left);
    REQUIRE(manager.split(PROJECT) == ToolWindowSplit::Primary);
    REQUIRE(manager.isVisible(PROJECT));
    REQUIRE(manager.anchor(STRUCTURE) == ToolWindowAnchor::Right);
    REQUIRE(manager.split(STRUCTURE) == ToolWindowSplit::Primary);
    REQUIRE_FALSE(manager.isVisible(STRUCTURE));
    REQUIRE_FALSE(manager.appliedLayout().has_value());
}

TEST_CASE("Changes after applying a layout don't modify it", "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const StoredSettingsGuard guard;
    const Run run;
    auto& manager = run.manager();
    manager.registerToolWindow(project().setInitiallyVisible(true),
                               new QLabel("project"));
    REQUIRE(manager.saveLayoutAs("Saved"));
    REQUIRE(manager.applyLayout("Saved"));

    manager.moveTo(PROJECT, ToolWindowAnchor::Right, ToolWindowSplit::Primary);
    manager.hide(PROJECT);
    REQUIRE(manager.appliedLayout() == "Saved");
    REQUIRE(manager.applyLayout("Saved"));

    REQUIRE(manager.anchor(PROJECT) == ToolWindowAnchor::Left);
    REQUIRE(manager.isVisible(PROJECT));
}

TEST_CASE("Renaming a layout keeps its arrangement and refuses taken names",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const StoredSettingsGuard guard;
    const Run run;
    auto& manager = run.manager();
    manager.registerToolWindow(project().setInitiallyVisible(true),
                               new QLabel("project"));
    REQUIRE(manager.saveLayoutAs("First"));
    REQUIRE(manager.saveLayoutAs("Second"));
    REQUIRE(manager.applyLayout("First"));

    REQUIRE_FALSE(manager.renameLayout("First", "Second"));
    REQUIRE_FALSE(manager.renameLayout("First", " "));
    REQUIRE_FALSE(manager.renameLayout("Missing", "Third"));
    REQUIRE(manager.renameLayout("First", "Renamed"));

    REQUIRE(manager.layouts() == QStringList{"Renamed", "Second"});
    REQUIRE(manager.appliedLayout() == "Renamed");
    manager.hide(PROJECT);
    REQUIRE(manager.applyLayout("Renamed"));
    REQUIRE(manager.isVisible(PROJECT));
}

TEST_CASE("Deleting a layout removes it", "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const StoredSettingsGuard guard;
    const Run run;
    auto& manager = run.manager();
    REQUIRE(manager.saveLayoutAs("First"));
    REQUIRE(manager.saveLayoutAs("Second"));
    REQUIRE(manager.applyLayout("First"));

    REQUIRE(manager.deleteLayout("First"));
    REQUIRE_FALSE(manager.deleteLayout("Missing"));

    REQUIRE(manager.layouts() == QStringList{"Second"});
    REQUIRE_FALSE(manager.appliedLayout().has_value());
    REQUIRE_FALSE(manager.applyLayout("First"));
}

TEST_CASE("Layouts, renames and deletions survive a restart", "[Application]")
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
        REQUIRE(first.manager().saveLayoutAs("Kept"));
        REQUIRE(first.manager().saveLayoutAs("Deleted"));
        REQUIRE(first.manager().saveLayoutAs("Old Name"));
        REQUIRE(first.manager().deleteLayout("Deleted"));
        REQUIRE(first.manager().renameLayout("Old Name", "New Name"));
        REQUIRE(first.manager().applyLayout("New Name"));
        first.exit();
    }

    const Run second;
    second.manager().registerToolWindow(project(), new QLabel("project"));
    REQUIRE(second.manager().layouts() == QStringList{"Kept", "New Name"});
    REQUIRE(second.manager().appliedLayout() == "New Name");
    second.manager().applyDefaultLayout();
    REQUIRE(second.manager().applyLayout("Kept"));

    REQUIRE(second.manager().anchor(PROJECT) == ToolWindowAnchor::Right);
    REQUIRE(second.manager().split(PROJECT) == ToolWindowSplit::Secondary);
    REQUIRE(second.manager().isVisible(PROJECT));
}

TEST_CASE("A layout keeps the place of a Tool Window that isn't registered",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const StoredSettingsGuard guard;
    {
        const Run first;
        first.manager().registerToolWindow(
            structure()
                .setDefaultPlace(ToolWindowAnchor::Bottom,
                                 ToolWindowSplit::Secondary)
                .setInitiallyVisible(true),
            new QLabel("structure"));
        first.manager().unregisterToolWindow(STRUCTURE);
        // Saved while Structure isn't registered.
        REQUIRE(first.manager().saveLayoutAs("Saved"));
        first.exit();
    }

    // A session without Structure applies the layout, then gets Structure
    // registered with other defaults.
    const Run second;
    second.manager().registerToolWindow(project(), new QLabel("project"));
    REQUIRE(second.manager().applyLayout("Saved"));
    second.manager().registerToolWindow(structure(), new QLabel("structure"));

    REQUIRE(second.manager().anchor(STRUCTURE) == ToolWindowAnchor::Bottom);
    REQUIRE(second.manager().split(STRUCTURE) == ToolWindowSplit::Secondary);
    REQUIRE(second.manager().isVisible(STRUCTURE));
}

TEST_CASE("Unreadable stored layouts start without layouts", "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const StoredSettingsGuard guard;
    StoredSettingsGuard::openSettings(false)->setValue(
        "State/ToolWindowLayouts", QByteArray("not layouts"));

    const Run run;

    REQUIRE(run.manager().layouts().isEmpty());
    REQUIRE(run.manager().saveLayoutAs("New"));
    REQUIRE(run.manager().layouts() == QStringList{"New"});
}
