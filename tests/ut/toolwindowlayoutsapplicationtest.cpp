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
#include <aide/toolwindowdescriptor.hpp>
#include <aide/toolwindowmanagerinterface.hpp>

using aide::HierarchicalId;
using aide::ToolWindowAnchor;
using aide::ToolWindowDescriptor;
using aide::ToolWindowSplit;
using Feature = aide::ApplicationConfig::Feature;

namespace
{
    constexpr const char* ORGANIZATION{"aide_company"};
    constexpr const char* APPLICATION{"aide_test"};

    struct StoredKey
    {
        bool versionable;
        const char* key;
    };
    // Every key these tests make aIDE write: the layouts, and what an exit
    // stores.
    constexpr std::array STORED_KEYS{
        StoredKey{.versionable = true,
                  .key         = "System/Behavior/AskExitConfirmation"},
        StoredKey{.versionable = false, .key = "Geometry/MainWindow"},
        StoredKey{.versionable = false, .key = "State/MainWindow"},
        StoredKey{.versionable = false, .key = "State/ToolWindows"},
        StoredKey{.versionable = false, .key = "State/ToolWindowLayouts"},
    };

    std::unique_ptr<QSettings> openSettings(bool versionable)
    {
        return std::make_unique<QSettings>(
            ORGANIZATION, versionable
                              ? QString(APPLICATION)
                              : QString(APPLICATION) + "_unversionable");
    }

    // The tests use real settings: starts each test without stored layouts
    // or arrangement, lets the main window close without the exit
    // confirmation, and puts every key back as it was afterwards.
    class StoredSettingsGuard
    {
    public:
        StoredSettingsGuard()
        {
            for (const auto& stored : STORED_KEYS) {
                const auto settings = openSettings(stored.versionable);
                if (settings->contains(stored.key)) {
                    m_previous[stored.key] = settings->value(stored.key);
                }
                settings->remove(stored.key);
            }
            openSettings(true)->setValue("System/Behavior/AskExitConfirmation",
                                         false);
        }

        ~StoredSettingsGuard()
        {
            for (const auto& stored : STORED_KEYS) {
                const auto settings = openSettings(stored.versionable);
                if (const auto it = m_previous.find(stored.key);
                    it != m_previous.end()) {
                    settings->setValue(stored.key, it->second);
                } else {
                    settings->remove(stored.key);
                }
            }
        }

        StoredSettingsGuard(const StoredSettingsGuard&)            = delete;
        StoredSettingsGuard& operator=(const StoredSettingsGuard&) = delete;
        StoredSettingsGuard(StoredSettingsGuard&&)                 = delete;
        StoredSettingsGuard& operator=(StoredSettingsGuard&&)      = delete;

    private:
        std::map<const char*, QVariant> m_previous;
    };

    // One run of an application with Tool Windows on.
    struct Run
    {
        static aide::ApplicationConfig prepare()
        {
            aide::Application::disableLoggingToConsole();
            aide::Application::setApplicationName(APPLICATION);
            aide::Application::setOrganizationName(ORGANIZATION);
            return aide::ApplicationConfig{}.setEnabled(Feature::ToolWindows,
                                                        true);
        }

        Run()
            : app{numberOfArgs, appName.data(), prepare()}
        {
            app.mainWindow()->setCentralWidget(new QLineEdit("central"));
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

        void exit() const { REQUIRE(mainWindow().close()); }

        int numberOfArgs{1};
        // NOLINTNEXTLINE
        std::array<char*, 1> appName{{const_cast<char*>(APPLICATION)}};
        aide::Application app;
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
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const StoredSettingsGuard guard;
    const Run run;
    run.manager().registerToolWindow(project(), new QLabel("project"));

    REQUIRE(run.manager().saveLayoutAs("Debugging"));
    REQUIRE(run.manager().saveLayoutAs("Reviewing"));

    REQUIRE(run.manager().layouts() == QStringList{"Debugging", "Reviewing"});
}

TEST_CASE("Saving a layout refuses an empty or taken name", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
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
    // Picks "Remove from Sidebar" in the options menu of the visible @p id.
    void removeFromBar(const QWidget& window, const HierarchicalId& id)
    {
        QAbstractButton* options{nullptr};
        for (auto* button : window.findChildren<QAbstractButton*>(
                 QString("aide_toolWindowOptions/%1").arg(id.name().c_str()))) {
            if (button->isVisible()) { options = button; }
        }
        REQUIRE(options != nullptr);

        bool removed{false};
        QTimer timer;
        timer.setInterval(0);
        QObject::connect(&timer, &QTimer::timeout, &timer, [&] {
            auto* menu =
                qobject_cast<QMenu*>(QApplication::activePopupWidget());
            if (menu == nullptr) { return; }
            timer.stop();
            menu->close();
            for (auto* action : menu->actions()) {
                if (action->text() == "Remove from Sidebar") {
                    action->trigger();
                    removed = true;
                }
            }
        });
        timer.start();
        options->click();
        REQUIRE(QTest::qWaitFor([&] { return removed; }));
    }
} // namespace

TEST_CASE(
    "Applying a layout restores Anchors, Splits, visibility and removed "
    "state",
    "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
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
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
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
    // The splitter handle a user drags to resize a Left Tool Window: the
    // vertical one just right of its content.
    QSplitterHandle* handleRightOf(const QWidget& window,
                                   const QWidget& content)
    {
        constexpr int reach{20};
        const int contentRight =
            content.mapTo(&window, QPoint{content.width(), 0}).x();
        for (auto* handle : window.findChildren<QSplitterHandle*>()) {
            if (!handle->isVisible() ||
                handle->orientation() != Qt::Horizontal) {
                continue;
            }
            const int left = handle->mapTo(&window, QPoint{0, 0}).x();
            if (left >= contentRight && left <= contentRight + reach) {
                return handle;
            }
        }
        return nullptr;
    }

    void dragHorizontally(QSplitterHandle& handle, int distance)
    {
        const QPoint start = handle.rect().center();
        const QPoint end   = start + QPoint{distance, 0};
        QMouseEvent press{
            QEvent::MouseButtonPress, start,          handle.mapToGlobal(start),
            Qt::LeftButton,           Qt::LeftButton, Qt::NoModifier};
        QMouseEvent move{QEvent::MouseMove,       end,
                         handle.mapToGlobal(end), Qt::NoButton,
                         Qt::LeftButton,          Qt::NoModifier};
        QMouseEvent release{QEvent::MouseButtonRelease,
                            end,
                            handle.mapToGlobal(end),
                            Qt::LeftButton,
                            Qt::NoButton,
                            Qt::NoModifier};
        QCoreApplication::sendEvent(&handle, &press);
        QCoreApplication::sendEvent(&handle, &move);
        QCoreApplication::sendEvent(&handle, &release);
    }

    // The content sits inside the dock widget's frame, so allow a few pixels.
    constexpr int FRAME_TOLERANCE{8};

    bool hasWidth(const QWidget& widget, int width)
    {
        return std::abs(widget.width() - width) <= FRAME_TOLERANCE;
    }
} // namespace

TEST_CASE("Applying a layout restores the View Modes", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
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
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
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
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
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
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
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
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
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
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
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
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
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
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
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
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const StoredSettingsGuard guard;
    openSettings(false)->setValue("State/ToolWindowLayouts",
                                  QByteArray("not layouts"));

    const Run run;

    REQUIRE(run.manager().layouts().isEmpty());
    REQUIRE(run.manager().saveLayoutAs("New"));
    REQUIRE(run.manager().layouts() == QStringList{"New"});
}
