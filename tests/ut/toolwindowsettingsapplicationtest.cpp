#include <array>
#include <cstdlib>
#include <map>
#include <memory>
#include <utility>

#include <catch2/catch_test_macros.hpp>

#include <QAction>
#include <QCheckBox>
#include <QCoreApplication>
#include <QIcon>
#include <QLabel>
#include <QPixmap>
#include <QPoint>
#include <QRect>
#include <QSettings>
#include <QString>
#include <QTest>
#include <QToolButton>
#include <QTreeView>
#include <QVariant>
#include <QWidget>

#include <aide/aideconstants.hpp>
#include <aide/application.hpp>
#include <aide/applicationconfig.hpp>
#include <aide/builtintoolwindows.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/settings/settingspageregistry.hpp>
#include <aide/toolwindowdescriptor.hpp>
#include <aide/toolwindowmanagerinterface.hpp>

using aide::HierarchicalId;
using aide::ToolWindowAnchor;
using aide::ToolWindowDescriptor;
using aide::ToolWindowSplit;
using aide::constants::CONSTANTS;
using Feature = aide::ApplicationConfig::Feature;

namespace
{
    constexpr const char* ORGANIZATION{"aide_company"};
    constexpr const char* APPLICATION{"aide_test"};

    // The check boxes of the Appearance page's Tool Windows section.
    constexpr const char* SHOW_BARS{"aide_showToolWindowBars"};
    constexpr const char* SHOW_NAMES{"aide_showToolWindowNames"};
    constexpr const char* SIDE_BY_SIDE_LEFT{"aide_sideBySideLeft"};
    constexpr const char* SIDE_BY_SIDE_RIGHT{"aide_sideBySideRight"};
    constexpr const char* WIDESCREEN{"aide_widescreenToolWindows"};
    constexpr const char* SIZE_PER_TOOL_WINDOW{"aide_rememberToolWindowSizes"};

    constexpr int WINDOW_WIDTH{1200};
    constexpr int WINDOW_HEIGHT{900};

    // The settings this file's tests change, as aIDE stores them: the Tool
    // Windows settings in the versionable store, and what an exit writes to
    // the unversionable one.
    struct StoredKey
    {
        bool versionable;
        const char* key;
    };
    constexpr std::array STORED_KEYS{
        StoredKey{.versionable = true,
                  .key         = "Appearance/ToolWindows/ShowBars"},
        StoredKey{.versionable = true,
                  .key         = "Appearance/ToolWindows/ShowNames"},
        StoredKey{.versionable = true,
                  .key         = "Appearance/ToolWindows/SideBySideLeft"},
        StoredKey{.versionable = true,
                  .key         = "Appearance/ToolWindows/SideBySideRight"},
        StoredKey{.versionable = true,
                  .key         = "Appearance/ToolWindows/Widescreen"},
        StoredKey{.versionable = true,
                  .key = "Appearance/ToolWindows/RememberSizePerToolWindow"},
        StoredKey{.versionable = true,
                  .key         = "System/Behavior/AskExitConfirmation"},
        StoredKey{.versionable = false, .key = "Geometry/MainWindow"},
        StoredKey{.versionable = false, .key = "State/MainWindow"},
        StoredKey{.versionable = false, .key = "State/ToolWindows"},
    };

    std::unique_ptr<QSettings> openSettings(bool versionable)
    {
        return std::make_unique<QSettings>(
            ORGANIZATION, versionable
                              ? QString(APPLICATION)
                              : QString(APPLICATION) + "_unversionable");
    }

    // Starts every test from the default Tool Windows settings and an empty
    // arrangement and puts the stored ones back afterwards, so no other test
    // sees this test's settings. Also lets the main window close without the
    // exit confirmation.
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

    // One run of an application: construct it to start, exit() to close the
    // main window as the user would.
    struct Run
    {
        static aide::ApplicationConfig prepare(bool toolWindows)
        {
            aide::Application::disableLoggingToConsole();
            aide::Application::setApplicationName(APPLICATION);
            aide::Application::setOrganizationName(ORGANIZATION);
            return aide::ApplicationConfig{}.setEnabled(Feature::ToolWindows,
                                                        toolWindows);
        }

        explicit Run(bool toolWindows = true)
            : app{numberOfArgs, appName.data(), prepare(toolWindows)}
        {
            app.mainWindow()->setCentralWidget(new QLabel("central"));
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

        [[nodiscard]] aide::core::SettingsPage* appearancePage() const
        {
            for (const auto& page :
                 app.settingsPageRegistry().settingsPages()) {
                if (page->helpTopicId() ==
                    aide::HelpTopicId{QStringLiteral("appearance")}) {
                    return page.get();
                }
            }
            return nullptr;
        }

        [[nodiscard]] QCheckBox* option(const char* name) const
        {
            auto* const page = appearancePage();
            REQUIRE(page != nullptr);
            return page->widget()->findChild<QCheckBox*>(name);
        }

        // Changes an option on the Appearance page and applies the page, as
        // the settings dialog's OK and Apply do.
        void setOption(const char* name, bool checked) const
        {
            auto* const box = option(name);
            REQUIRE(box != nullptr);
            box->setChecked(checked);
            REQUIRE(appearancePage()->isModified());
            appearancePage()->apply();
            REQUIRE_FALSE(appearancePage()->isModified());
        }

        // Tool Window names must be string literals: IDs keep the pointer.
        // Adds a visible Tool Window and returns its content.
        [[nodiscard]] QWidget* addVisible(
            const char* name, ToolWindowAnchor anchor,
            ToolWindowSplit split = ToolWindowSplit::Primary) const
        {
            return addContent(ToolWindowDescriptor{HierarchicalId(name), name}
                                  .setDefaultPlace(anchor, split)
                                  .setInitiallyVisible(true));
        }

        [[nodiscard]] QWidget* addContent(
            const ToolWindowDescriptor& descriptor) const
        {
            auto* const content = new QLabel(descriptor.id().name().c_str());
            REQUIRE(manager().registerToolWindow(descriptor, content));
            return content;
        }

        void add(const ToolWindowDescriptor& descriptor) const
        {
            REQUIRE(addContent(descriptor) != nullptr);
        }

        [[nodiscard]] QAction* activateAction(const char* name) const
        {
            auto* const action =
                app.actionRegistry()
                    ->action(CONSTANTS().WINDOW_TOOL_WINDOWS.addLevel(name))
                    .value_or(nullptr);
            REQUIRE(action != nullptr);
            return action;
        }

        [[nodiscard]] QWidget* bar(const char* anchor) const
        {
            return mainWindow().findChild<QWidget*>(
                QString("aide_toolWindowBar/%1").arg(anchor));
        }

        [[nodiscard]] QToolButton* barButton(const char* name) const
        {
            return mainWindow().findChild<QToolButton*>(
                QString("aide_toolWindowBarButton/%1").arg(name));
        }

        // Where @p widget is, in main window coordinates.
        [[nodiscard]] QRect placeOf(const QWidget& widget) const
        {
            return {widget.mapTo(&mainWindow(), QPoint{0, 0}), widget.size()};
        }

        int numberOfArgs{1};
        // NOLINTNEXTLINE
        std::array<char*, 1> appName{{const_cast<char*>(APPLICATION)}};
        aide::Application app;
    };

    // Lets queued layout and resize work finish.
    void settle()
    {
        constexpr int layoutTime{50};
        QTest::qWait(layoutTime);
        QCoreApplication::processEvents();
    }

    // The content sits inside the dock widget's frame, so allow a few pixels.
    constexpr int FRAME_TOLERANCE{8};

    bool hasWidth(const QWidget& widget, int width)
    {
        return std::abs(widget.width() - width) <= FRAME_TOLERANCE;
    }

    constexpr int PROJECT_WIDTH{300};
    constexpr int STRUCTURE_WIDTH{150};

    struct Contents
    {
        QWidget* project{nullptr};
        QWidget* structure{nullptr};
    };

    // Shows Project, then Structure in its place, both at Left/Primary with
    // different initial sizes.
    Contents showOneAfterTheOther(const Run& run)
    {
        run.mainWindow().resize(WINDOW_WIDTH, WINDOW_HEIGHT);
        run.showMainWindow();
        auto* const project = run.addContent(
            ToolWindowDescriptor{HierarchicalId("Project"), "Project"}
                .setInitialSize(PROJECT_WIDTH)
                .setInitiallyVisible(true));
        REQUIRE(
            QTest::qWaitFor([&] { return hasWidth(*project, PROJECT_WIDTH); }));
        auto* const structure = run.addContent(
            ToolWindowDescriptor{HierarchicalId("Structure"), "Structure"}
                .setInitialSize(STRUCTURE_WIDTH));
        run.manager().show(HierarchicalId("Structure"));
        settle();
        return {.project = project, .structure = structure};
    }
} // namespace

TEST_CASE("The Tool Windows settings section appears only with Tool Windows on",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const StoredSettingsGuard guard;
    {
        const Run withoutToolWindows{false};
        REQUIRE(withoutToolWindows.appearancePage() != nullptr);
        REQUIRE(withoutToolWindows.option(SHOW_BARS) == nullptr);
    }

    const Run withToolWindows;
    REQUIRE(withToolWindows.option(SHOW_BARS) != nullptr);
    REQUIRE(withToolWindows.option(SHOW_BARS)->isChecked());
}

TEST_CASE("Hidden Tool Window Bars leave the Tool Windows reachable",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const StoredSettingsGuard guard;
    const Run run;
    run.showMainWindow();
    run.add(ToolWindowDescriptor{HierarchicalId("Project"), "Project"});
    REQUIRE(run.bar("Left")->isVisible());

    run.setOption(SHOW_BARS, false);

    REQUIRE_FALSE(run.bar("Left")->isVisible());
    // The More Tool Windows button goes with its bar.
    REQUIRE_FALSE(run.mainWindow()
                      .findChild<QWidget*>("aide_moreToolWindows")
                      ->isVisible());
    run.activateAction("Project")->trigger();
    REQUIRE(run.manager().isVisible(HierarchicalId("Project")));
    // Tool Windows added while the bars are hidden don't bring them back.
    run.add(ToolWindowDescriptor{HierarchicalId("Problems"), "Problems"}
                .setDefaultPlace(ToolWindowAnchor::Bottom,
                                 ToolWindowSplit::Primary));
    REQUIRE_FALSE(run.bar("Bottom")->isVisible());

    run.setOption(SHOW_BARS, true);

    REQUIRE(run.bar("Left")->isVisible());
    REQUIRE(run.bar("Bottom")->isVisible());
}

TEST_CASE("Tool Window names show under the bar icons", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    constexpr int iconSize{16};
    const StoredSettingsGuard guard;
    const Run run;
    QPixmap pixmap{iconSize, iconSize};
    pixmap.fill(Qt::red);
    run.add(ToolWindowDescriptor{HierarchicalId("Project"), "Project"}.setIcon(
        QIcon{pixmap}));
    run.add(ToolWindowDescriptor{HierarchicalId("Structure"), "Structure"});
    REQUIRE(run.barButton("Project")->toolButtonStyle() ==
            Qt::ToolButtonIconOnly);
    REQUIRE(run.barButton("Structure")->text() == "S");

    run.setOption(SHOW_NAMES, true);

    REQUIRE(run.barButton("Project")->toolButtonStyle() ==
            Qt::ToolButtonTextUnderIcon);
    REQUIRE(run.barButton("Project")->text() == "Project");
    REQUIRE(run.barButton("Structure")->text() == "Structure");
    // Added later, a Tool Window's button follows the option too.
    run.add(ToolWindowDescriptor{HierarchicalId("Problems"), "Problems"});
    REQUIRE(run.barButton("Problems")->text() == "Problems");

    run.setOption(SHOW_NAMES, false);

    REQUIRE(run.barButton("Project")->toolButtonStyle() ==
            Qt::ToolButtonIconOnly);
    REQUIRE(run.barButton("Structure")->text() == "S");
}

TEST_CASE("Side-by-side layout on the left puts the Splits next to each other",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const StoredSettingsGuard guard;
    const Run run;
    run.mainWindow().resize(WINDOW_WIDTH, WINDOW_HEIGHT);
    run.showMainWindow();
    const auto* const primary =
        run.addVisible("Project", ToolWindowAnchor::Left);
    const auto* const secondary = run.addVisible(
        "Structure", ToolWindowAnchor::Left, ToolWindowSplit::Secondary);
    settle();
    REQUIRE(run.placeOf(*primary).bottom() < run.placeOf(*secondary).top());

    run.setOption(SIDE_BY_SIDE_LEFT, true);
    settle();

    // The Primary Split stays at the edge.
    REQUIRE(run.placeOf(*primary).right() < run.placeOf(*secondary).left());
    REQUIRE(run.placeOf(*primary).top() == run.placeOf(*secondary).top());
    REQUIRE(run.manager().isVisible(HierarchicalId("Project")));
    REQUIRE(run.manager().isVisible(HierarchicalId("Structure")));

    run.setOption(SIDE_BY_SIDE_LEFT, false);
    settle();

    REQUIRE(run.placeOf(*primary).bottom() < run.placeOf(*secondary).top());
}

TEST_CASE("Side-by-side layout on the right puts the Splits next to each other",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const StoredSettingsGuard guard;
    const Run run;
    run.mainWindow().resize(WINDOW_WIDTH, WINDOW_HEIGHT);
    run.showMainWindow();
    run.setOption(SIDE_BY_SIDE_RIGHT, true);
    // Shown after the option is applied, and one after the other.
    const auto* const secondary = run.addVisible(
        "Structure", ToolWindowAnchor::Right, ToolWindowSplit::Secondary);
    const auto* const primary =
        run.addVisible("Project", ToolWindowAnchor::Right);
    // The left side keeps its stacked layout.
    const auto* const left = run.addVisible("Commit", ToolWindowAnchor::Left);
    const auto* const leftSecondary = run.addVisible(
        "Bookmarks", ToolWindowAnchor::Left, ToolWindowSplit::Secondary);
    settle();

    // The Primary Split stays at the edge.
    REQUIRE(run.placeOf(*secondary).right() < run.placeOf(*primary).left());
    REQUIRE(run.placeOf(*primary).top() == run.placeOf(*secondary).top());
    REQUIRE(run.placeOf(*left).bottom() < run.placeOf(*leftSecondary).top());
}

TEST_CASE("Widescreen layout runs the side Tool Windows the full height",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const StoredSettingsGuard guard;
    const Run run;
    run.mainWindow().resize(WINDOW_WIDTH, WINDOW_HEIGHT);
    run.showMainWindow();
    const auto* const left = run.addVisible("Project", ToolWindowAnchor::Left);
    const auto* const right =
        run.addVisible("Structure", ToolWindowAnchor::Right);
    const auto* const bottom =
        run.addVisible("Problems", ToolWindowAnchor::Bottom);
    settle();
    // Bottom spans the full width, below the side Tool Windows.
    REQUIRE(run.placeOf(*left).bottom() < run.placeOf(*bottom).top());
    REQUIRE(run.placeOf(*bottom).left() <= run.placeOf(*left).left());

    run.setOption(WIDESCREEN, true);
    settle();

    // The sides reach below the top of Bottom, which sits between them.
    REQUIRE(run.placeOf(*left).bottom() > run.placeOf(*bottom).top());
    REQUIRE(run.placeOf(*right).bottom() > run.placeOf(*bottom).top());
    REQUIRE(run.placeOf(*left).right() < run.placeOf(*bottom).left());
    REQUIRE(run.placeOf(*bottom).right() < run.placeOf(*right).left());

    run.setOption(WIDESCREEN, false);
    settle();

    REQUIRE(run.placeOf(*left).bottom() < run.placeOf(*bottom).top());
}

TEST_CASE("Each Tool Window keeps its own size by default", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const StoredSettingsGuard guard;
    const Run run;
    REQUIRE(run.option(SIZE_PER_TOOL_WINDOW)->isChecked());
    const auto contents = showOneAfterTheOther(run);

    REQUIRE(QTest::qWaitFor(
        [&] { return hasWidth(*contents.structure, STRUCTURE_WIDTH); }));

    run.manager().show(HierarchicalId("Project"));

    REQUIRE(QTest::qWaitFor(
        [&] { return hasWidth(*contents.project, PROJECT_WIDTH); }));
}

TEST_CASE("Without a size for each Tool Window a Split shares one size",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const StoredSettingsGuard guard;
    const Run run;
    run.setOption(SIZE_PER_TOOL_WINDOW, false);
    const auto contents = showOneAfterTheOther(run);

    // The size Project left behind, not Structure's own.
    REQUIRE(QTest::qWaitFor(
        [&] { return hasWidth(*contents.structure, PROJECT_WIDTH); }));
}

namespace
{
    constexpr std::array ALL_OPTIONS{SHOW_BARS,         SHOW_NAMES,
                                     SIDE_BY_SIDE_LEFT, SIDE_BY_SIDE_RIGHT,
                                     WIDESCREEN,        SIZE_PER_TOOL_WINDOW};
    constexpr std::array DEFAULT_OPTIONS{true,  false, false,
                                         false, false, true};
    constexpr std::array FLIPPED_OPTIONS{false, true, true, true, true, false};

    // Whether each of ALL_OPTIONS is checked; false for a missing one.
    std::array<bool, ALL_OPTIONS.size()> checkedOptions(const Run& run)
    {
        std::array<bool, ALL_OPTIONS.size()> checked{};
        for (std::size_t i = 0; i < ALL_OPTIONS.size(); ++i) {
            const auto* const box = run.option(ALL_OPTIONS.at(i));
            checked.at(i)         = box != nullptr && box->isChecked();
        }
        return checked;
    }
} // namespace

TEST_CASE("Tool Windows settings survive a restart", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const StoredSettingsGuard guard;
    {
        const Run first;
        REQUIRE(checkedOptions(first) == DEFAULT_OPTIONS);
        for (const auto* name : ALL_OPTIONS) {
            first.option(name)->toggle();
        }
        first.appearancePage()->apply();
        first.exit();
    }

    const Run second;
    second.showMainWindow();
    REQUIRE(checkedOptions(second) == FLIPPED_OPTIONS);
    REQUIRE_FALSE(second.appearancePage()->isModified());
    second.add(ToolWindowDescriptor{HierarchicalId("Project"), "Project"});
    REQUIRE_FALSE(second.bar("Left")->isVisible());
    REQUIRE(second.barButton("Project")->text() == "Project");
}

namespace
{
    // The visible title bar of the Tool Window @p name, which a user drags.
    QWidget* titleBar(const QWidget& window, const char* name)
    {
        for (auto* widget : window.findChildren<QWidget*>(
                 QString("aide_toolWindowTitleBar/%1").arg(name))) {
            if (widget->isVisible()) { return widget; }
        }
        return nullptr;
    }

    // Drags the title bar of @p name and drops it at the point given as
    // fractions @p across and @p down of the docking area's width and height.
    void dragTo(const QWidget& window, const char* name, double across,
                double down)
    {
        auto* const title = titleBar(window, name);
        REQUIRE(title != nullptr);
        auto* const area = window.findChild<QWidget*>("aide_dockManager");
        REQUIRE(area != nullptr);
        const auto end = title->mapFrom(
            area, QPoint{static_cast<int>(area->width() * across),
                         static_cast<int>(area->height() * down)});

        QTest::mousePress(title, Qt::LeftButton, {}, title->rect().center());
        QTest::mouseMove(title, end);
        QTest::mouseRelease(title, Qt::LeftButton, {}, end);
        QCoreApplication::processEvents();
    }
} // namespace

TEST_CASE("Side by side a drop at the edge goes to the Primary Split",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    // In the drop bands along the side edges, a quarter of the width each.
    constexpr double innerHalfOfLeftBand{0.2};
    constexpr double outerHalfOfRightBand{0.95};
    constexpr double upper{0.3};
    constexpr double lower{0.7};
    const StoredSettingsGuard guard;
    const Run run;
    run.mainWindow().resize(WINDOW_WIDTH, WINDOW_HEIGHT);
    run.showMainWindow();
    run.setOption(SIDE_BY_SIDE_LEFT, true);
    run.setOption(SIDE_BY_SIDE_RIGHT, true);
    REQUIRE(run.addVisible("Problems", ToolWindowAnchor::Bottom) != nullptr);
    const HierarchicalId problems{"Problems"};

    // Stacked, these would be Left/Primary and Right/Secondary.
    dragTo(run.mainWindow(), "Problems", innerHalfOfLeftBand, upper);

    REQUIRE(QTest::qWaitFor([&] {
        return run.manager().anchor(problems) == ToolWindowAnchor::Left;
    }));
    REQUIRE(run.manager().split(problems) == ToolWindowSplit::Secondary);

    dragTo(run.mainWindow(), "Problems", outerHalfOfRightBand, lower);

    REQUIRE(QTest::qWaitFor([&] {
        return run.manager().anchor(problems) == ToolWindowAnchor::Right;
    }));
    REQUIRE(run.manager().split(problems) == ToolWindowSplit::Primary);
}

TEST_CASE("The Log Tool Window stays at Bottom/Primary when the layout changes",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const StoredSettingsGuard guard;
    const Run run;
    run.mainWindow().resize(WINDOW_WIDTH, WINDOW_HEIGHT);
    run.showMainWindow();
    const auto* const project =
        run.addVisible("Project", ToolWindowAnchor::Left);
    REQUIRE(run.addVisible("Structure", ToolWindowAnchor::Left,
                           ToolWindowSplit::Secondary) != nullptr);
    const auto& log = aide::logToolWindowId();
    REQUIRE(run.app.enableLogToolWindow());
    run.manager().show(log);
    settle();
    const auto* const records =
        run.mainWindow().findChild<QTreeView*>("aide_logRecords");
    REQUIRE(records != nullptr);
    REQUIRE(records->isVisible());

    run.setOption(WIDESCREEN, true);
    run.setOption(SIDE_BY_SIDE_LEFT, true);
    settle();

    // Placed again, with the same content, between the side Tool Windows.
    REQUIRE(run.manager().isVisible(log));
    REQUIRE(run.manager().anchor(log) == ToolWindowAnchor::Bottom);
    REQUIRE(run.manager().split(log) == ToolWindowSplit::Primary);
    REQUIRE(run.mainWindow().findChild<QTreeView*>("aide_logRecords") ==
            records);
    REQUIRE(records->isVisible());
    REQUIRE(run.placeOf(*project).right() < run.placeOf(*records).left());
    REQUIRE(run.placeOf(*project).bottom() > run.placeOf(*records).top());

    // Hidden while the layout changes back, it is shown below the sides.
    run.manager().hide(log);
    run.setOption(WIDESCREEN, false);
    run.manager().show(log);
    settle();

    REQUIRE(run.manager().anchor(log) == ToolWindowAnchor::Bottom);
    REQUIRE(records->isVisible());
    REQUIRE(run.placeOf(*project).bottom() < run.placeOf(*records).top());
}
