#include <array>
#include <string>

#include <catch2/catch_test_macros.hpp>

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QContextMenuEvent>
#include <QFrame>
#include <QIcon>
#include <QLabel>
#include <QPixmap>
#include <QTest>
#include <QWidget>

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
    // An Application with Tool Windows on, a central widget, and Tool
    // Windows named and titled alike.
    struct ToolWindowBarsApplication : aide::test::ToolWindowTestApplication
    {
        ToolWindowBarsApplication()
        {
            app.mainWindow()->setCentralWidget(new QLabel("central"));
        }

        // Tool Window names must be string literals: IDs keep the pointer.
        void add(const char* name, ToolWindowAnchor anchor,
                 ToolWindowSplit split = ToolWindowSplit::Primary) const
        {
            add(ToolWindowDescriptor{HierarchicalId(name), name}
                    .setDefaultPlace(anchor, split));
        }

        void add(const ToolWindowDescriptor& descriptor) const
        {
            manager().registerToolWindow(
                descriptor, new QLabel(descriptor.id().name().c_str()));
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
    };

    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId PROJECT{HierarchicalId("Project")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const QKeySequence ALT_1{Qt::ALT | Qt::Key_1};

    QString anchorName(ToolWindowAnchor anchor)
    {
        switch (anchor) {
        case ToolWindowAnchor::Left:
            return "Left";
        case ToolWindowAnchor::Right:
            return "Right";
        case ToolWindowAnchor::Bottom:
            return "Bottom";
        }
        return {};
    }

    QWidget* bar(const QWidget& window, ToolWindowAnchor anchor)
    {
        return window.findChild<QWidget*>(
            QString("aide_toolWindowBar/%1").arg(anchorName(anchor)));
    }

    QAbstractButton* barButton(const QWidget& window, const char* name)
    {
        return window.findChild<QAbstractButton*>(
            QString("aide_toolWindowBarButton/%1").arg(name));
    }

    QAbstractButton* hideButton(const QWidget& window, const char* name)
    {
        for (auto* button : window.findChildren<QAbstractButton*>(
                 QString("aide_hideToolWindow/%1").arg(name))) {
            if (button->isVisible()) { return button; }
        }
        return nullptr;
    }

    // The tooltips of the visible Tool Window buttons on @p anchor's bar,
    // sorted; the More Tool Windows button doesn't count.
    QStringList buttonsOn(const QWidget& window, ToolWindowAnchor anchor)
    {
        QStringList names;
        const auto* const anchorBar = bar(window, anchor);
        if (anchorBar == nullptr) { return names; }
        for (const auto* button : anchorBar->findChildren<QAbstractButton*>()) {
            if (button->isVisible() &&
                button->objectName().startsWith("aide_toolWindowBarButton/")) {
                names << button->toolTip();
            }
        }
        names.sort();
        return names;
    }

    // The visible separator on @p anchor's bar, if any.
    QFrame* separatorOn(const QWidget& window, ToolWindowAnchor anchor)
    {
        const auto* const anchorBar = bar(window, anchor);
        if (anchorBar == nullptr) { return nullptr; }
        for (auto* frame : anchorBar->findChildren<QFrame*>()) {
            if (frame->isVisible() && (frame->frameShape() == QFrame::HLine ||
                                       frame->frameShape() == QFrame::VLine)) {
                return frame;
            }
        }
        return nullptr;
    }

    QRect rectIn(const QWidget& widget, const QWidget& window)
    {
        return {widget.mapTo(&window, QPoint{0, 0}), widget.size()};
    }
} // namespace

TEST_CASE("Each Tool Window Bar shows a button per Tool Window on its Anchor",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const ToolWindowBarsApplication fixture;
    fixture.add("Project", ToolWindowAnchor::Left);
    fixture.add("Structure", ToolWindowAnchor::Left,
                ToolWindowSplit::Secondary);
    fixture.add("Notifications", ToolWindowAnchor::Right);
    fixture.add("Log", ToolWindowAnchor::Bottom);
    fixture.showMainWindow();

    REQUIRE(buttonsOn(fixture.mainWindow(), ToolWindowAnchor::Left) ==
            QStringList{"Project", "Structure"});
    REQUIRE(buttonsOn(fixture.mainWindow(), ToolWindowAnchor::Right) ==
            QStringList{"Notifications"});
    REQUIRE(buttonsOn(fixture.mainWindow(), ToolWindowAnchor::Bottom) ==
            QStringList{"Log"});
}

TEST_CASE("The Tool Window Bars sit on the main window's edges",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const ToolWindowBarsApplication fixture;
    fixture.add("Project", ToolWindowAnchor::Left);
    fixture.add("Notifications", ToolWindowAnchor::Right);
    fixture.add("Log", ToolWindowAnchor::Bottom);
    fixture.showMainWindow();
    const auto& window = fixture.mainWindow();
    const auto central = rectIn(*window.centralWidget(), window);

    REQUIRE(rectIn(*barButton(window, "Project"), window).right() <
            central.left());
    REQUIRE(rectIn(*barButton(window, "Notifications"), window).left() >
            central.right());
    REQUIRE(rectIn(*barButton(window, "Log"), window).top() > central.bottom());
}

TEST_CASE("A separator on a Tool Window Bar divides its Splits",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const ToolWindowBarsApplication fixture;
    fixture.add("Structure", ToolWindowAnchor::Left,
                ToolWindowSplit::Secondary);
    fixture.add("Project", ToolWindowAnchor::Left);
    fixture.add("Log", ToolWindowAnchor::Bottom);
    fixture.add("Terminal", ToolWindowAnchor::Bottom,
                ToolWindowSplit::Secondary);
    fixture.add("Notifications", ToolWindowAnchor::Right);
    fixture.showMainWindow();
    const auto& window = fixture.mainWindow();

    const auto* const left = separatorOn(window, ToolWindowAnchor::Left);
    REQUIRE(left != nullptr);
    REQUIRE(rectIn(*barButton(window, "Project"), window).bottom() <
            rectIn(*left, window).top());
    REQUIRE(rectIn(*left, window).bottom() <
            rectIn(*barButton(window, "Structure"), window).top());

    const auto* const bottom = separatorOn(window, ToolWindowAnchor::Bottom);
    REQUIRE(bottom != nullptr);
    REQUIRE(rectIn(*barButton(window, "Log"), window).right() <
            rectIn(*bottom, window).left());
    REQUIRE(rectIn(*bottom, window).right() <
            rectIn(*barButton(window, "Terminal"), window).left());

    // A single Split needs no separator.
    REQUIRE(separatorOn(window, ToolWindowAnchor::Right) == nullptr);
}

TEST_CASE("Clicking a Tool Window Bar button toggles its Tool Window",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const ToolWindowBarsApplication fixture;
    fixture.add("Project", ToolWindowAnchor::Left);
    fixture.showMainWindow();
    auto* const button = barButton(fixture.mainWindow(), "Project");
    REQUIRE(button != nullptr);
    const bool checkedWhileHidden = button->isChecked();

    QTest::mouseClick(button, Qt::LeftButton);
    const bool shownByClick = fixture.manager().isVisible(PROJECT);
    const bool checkedShown = button->isChecked();
    QTest::mouseClick(button, Qt::LeftButton);

    REQUIRE_FALSE(checkedWhileHidden);
    REQUIRE(shownByClick);
    REQUIRE(checkedShown);
    REQUIRE_FALSE(fixture.manager().isVisible(PROJECT));
    REQUIRE_FALSE(button->isChecked());
}

TEST_CASE("A bar button is highlighted however its Tool Window is shown",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const ToolWindowBarsApplication fixture;
    fixture.add("Project", ToolWindowAnchor::Left);
    fixture.add("Structure", ToolWindowAnchor::Left);
    fixture.showMainWindow();
    const auto& window    = fixture.mainWindow();
    auto* const project   = barButton(window, "Project");
    auto* const structure = barButton(window, "Structure");

    fixture.manager().show(PROJECT);
    const bool checkedByApi = project->isChecked();
    fixture.manager().show(HierarchicalId("Structure"));
    const bool checkedAfterReplaced = project->isChecked();
    const bool structureChecked     = structure->isChecked();
    fixture.activateAction("Project")->trigger();
    const bool checkedByAction = project->isChecked();
    hideButton(window, "Project")->click();

    REQUIRE(checkedByApi);
    REQUIRE_FALSE(checkedAfterReplaced);
    REQUIRE(structureChecked);
    REQUIRE(checkedByAction);
    REQUIRE_FALSE(project->isChecked());
    REQUIRE_FALSE(fixture.manager().isVisible(PROJECT));
}

TEST_CASE("Only the Active Tool Window's bar button has the active highlight",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const ToolWindowBarsApplication fixture;
    fixture.add("Project", ToolWindowAnchor::Left);
    fixture.add("Log", ToolWindowAnchor::Bottom);
    fixture.showMainWindow();
    const auto* const project = barButton(fixture.mainWindow(), "Project");
    const auto* const log     = barButton(fixture.mainWindow(), "Log");
    const auto isActive       = [](const QAbstractButton* button) {
        return button->property("activeToolWindow").toBool();
    };

    fixture.manager().show(PROJECT);
    const bool activeWhenOnlyShown = isActive(project);
    fixture.activateAction("Project")->trigger();
    const bool activeWhenActivated = isActive(project);
    fixture.activateAction("Log")->trigger();
    const bool projectActiveAfterLog = isActive(project);
    const bool logActive             = isActive(log);
    fixture.manager().hide(HierarchicalId("Log"));

    REQUIRE_FALSE(activeWhenOnlyShown);
    REQUIRE(activeWhenActivated);
    REQUIRE_FALSE(projectActiveAfterLog);
    REQUIRE(logActive);
    REQUIRE_FALSE(isActive(log));
    // Still visible, so still highlighted as such.
    REQUIRE(project->isChecked());
}

TEST_CASE("Bar buttons are equally large and centered in their bar",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const ToolWindowBarsApplication fixture;
    constexpr int pixmapSize{64};
    QPixmap pixmap{pixmapSize, pixmapSize};
    pixmap.fill(Qt::red);
    fixture.add(
        ToolWindowDescriptor{PROJECT, "Project"}.setIcon(QIcon{pixmap}));
    fixture.add("Structure", ToolWindowAnchor::Left);
    fixture.add("Log", ToolWindowAnchor::Bottom);
    fixture.showMainWindow();
    const auto& window         = fixture.mainWindow();
    const auto* const withIcon = barButton(window, "Project");
    const auto* const letter   = barButton(window, "Structure");
    const auto* const onBottom = barButton(window, "Log");
    const auto* const more =
        window.findChild<QAbstractButton*>("aide_moreToolWindows");
    const auto* const leftBar   = bar(window, ToolWindowAnchor::Left);
    const auto* const bottomBar = bar(window, ToolWindowAnchor::Bottom);

    REQUIRE(withIcon->size() == letter->size());
    // Some styles pad a button with a menu; the "⋯" button must not widen
    // the bar, and with it every button on it.
    REQUIRE(more->size() == withIcon->size());
    REQUIRE(withIcon->width() == withIcon->height());
    REQUIRE(rectIn(*withIcon, *leftBar).center().x() ==
            leftBar->rect().center().x());
    REQUIRE(rectIn(*letter, *leftBar).center().x() ==
            leftBar->rect().center().x());
    REQUIRE(rectIn(*onBottom, *bottomBar).center().y() ==
            bottomBar->rect().center().y());
}

TEST_CASE("Right-clicking a Tool Window Bar button does nothing",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const ToolWindowBarsApplication fixture;
    fixture.add("Project", ToolWindowAnchor::Left);
    fixture.showMainWindow();
    auto* const button = barButton(fixture.mainWindow(), "Project");

    QTest::mouseClick(button, Qt::RightButton);
    const QPoint inside{1, 1};
    QContextMenuEvent event(QContextMenuEvent::Mouse, inside,
                            button->mapToGlobal(inside));
    QApplication::sendEvent(button, &event);

    REQUIRE_FALSE(fixture.manager().isVisible(PROJECT));
    REQUIRE_FALSE(button->isChecked());
    REQUIRE(QApplication::activePopupWidget() == nullptr);
}

TEST_CASE("A bar button's tooltip shows the title and shortcut",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const ToolWindowBarsApplication fixture;
    fixture.add(
        ToolWindowDescriptor{PROJECT, "Project"}.setDefaultShortcut(ALT_1));
    fixture.add("Structure", ToolWindowAnchor::Left);

    REQUIRE(
        barButton(fixture.mainWindow(), "Project")->toolTip() ==
        QString("Project (%1)").arg(ALT_1.toString(QKeySequence::NativeText)));
    REQUIRE(barButton(fixture.mainWindow(), "Structure")->toolTip() ==
            "Structure");
}

TEST_CASE("A bar button's tooltip follows the Keymap", "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const ToolWindowBarsApplication fixture;
    fixture.add(
        ToolWindowDescriptor{PROJECT, "Project"}.setDefaultShortcut(ALT_1));
    const auto activateId = CONSTANTS().WINDOW_TOOL_WINDOWS.addLevel("Project");
    const QKeySequence userShortcut{Qt::CTRL | Qt::SHIFT | Qt::Key_P};
    auto* const button = barButton(fixture.mainWindow(), "Project");

    fixture.app.actionRegistry()->modifyShortcutsForAction(activateId,
                                                           {userShortcut});
    const auto changedToolTip = button->toolTip();
    fixture.app.actionRegistry()->modifyShortcutsForAction(activateId, {});
    const auto removedToolTip = button->toolTip();
    // Back to the default, so the persisted Keymap entry doesn't leak.
    fixture.app.actionRegistry()->modifyShortcutsForAction(activateId, {ALT_1});

    REQUIRE(changedToolTip ==
            QString("Project (%1)")
                .arg(userShortcut.toString(QKeySequence::NativeText)));
    REQUIRE(removedToolTip == "Project");
}

TEST_CASE("A bar button shows the icon, else the title's first letter",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const ToolWindowBarsApplication fixture;
    constexpr int iconSize{16};
    QPixmap pixmap{iconSize, iconSize};
    pixmap.fill(Qt::red);
    fixture.add(
        ToolWindowDescriptor{PROJECT, "Project"}.setIcon(QIcon{pixmap}));
    fixture.add("Structure", ToolWindowAnchor::Left);
    fixture.showMainWindow();
    const auto* const withIcon = barButton(fixture.mainWindow(), "Project");
    const auto* const withoutIcon =
        barButton(fixture.mainWindow(), "Structure");

    REQUIRE_FALSE(withIcon->icon().isNull());
    REQUIRE(withIcon->text().isEmpty());
    REQUIRE(withoutIcon->icon().isNull());
    REQUIRE(withoutIcon->text() == "S");
}

TEST_CASE("The icon is large on the bar button and absent from the title bar",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const ToolWindowBarsApplication fixture;
    constexpr int pixmapSize{64};
    constexpr int barIconSize{22};
    QPixmap pixmap{pixmapSize, pixmapSize};
    pixmap.fill(Qt::red);
    fixture.add(ToolWindowDescriptor{PROJECT, "Project"}
                    .setIcon(QIcon{pixmap})
                    .setInitiallyVisible(true));
    fixture.showMainWindow();
    const auto* const button = barButton(fixture.mainWindow(), "Project");
    const auto* const title =
        aide::test::titleBar(fixture.mainWindow(), PROJECT);
    REQUIRE(button != nullptr);
    REQUIRE(title != nullptr);

    REQUIRE(button->iconSize() == QSize{barIconSize, barIconSize});
    const auto labels = title->findChildren<QLabel*>();
    REQUIRE_FALSE(labels.isEmpty());
    for (const auto* label : labels) {
        REQUIRE(label->pixmap().isNull());
    }
}

TEST_CASE(
    "Registering and unregistering at runtime adds and removes the "
    "bar button",
    "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const ToolWindowBarsApplication fixture;
    fixture.showMainWindow();
    const auto& window = fixture.mainWindow();

    fixture.add("Project", ToolWindowAnchor::Left);
    const auto added = buttonsOn(window, ToolWindowAnchor::Left);
    fixture.manager().unregisterToolWindow(PROJECT);
    const auto afterUnregister = buttonsOn(window, ToolWindowAnchor::Left);
    QApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    REQUIRE(added == QStringList{"Project"});
    REQUIRE(afterUnregister.isEmpty());
    REQUIRE(barButton(window, "Project") == nullptr);
}

TEST_CASE("A re-registered Tool Window's button is on its remembered bar",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const ToolWindowBarsApplication fixture;
    fixture.showMainWindow();
    fixture.add("Project", ToolWindowAnchor::Right);
    fixture.manager().unregisterToolWindow(PROJECT);

    // The defaults now say Left; the remembered place wins.
    fixture.add("Project", ToolWindowAnchor::Left);

    REQUIRE(buttonsOn(fixture.mainWindow(), ToolWindowAnchor::Right) ==
            QStringList{"Project"});
    REQUIRE(buttonsOn(fixture.mainWindow(), ToolWindowAnchor::Left).isEmpty());
}
