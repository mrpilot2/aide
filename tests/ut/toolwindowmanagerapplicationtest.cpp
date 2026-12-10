#include <array>
#include <cstdlib>
#include <string>

#include <catch2/catch_test_macros.hpp>

#include <QAbstractButton>
#include <QCoreApplication>
#include <QEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPointer>
#include <QSignalSpy>
#include <QTest>

#include <aide/aideconstants.hpp>
#include <aide/application.hpp>
#include <aide/applicationconfig.hpp>
#include <aide/hierarchicalid.hpp>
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
    // An Application with Tool Windows on and a central widget, so Tool
    // Window placement can be checked against the central content.
    struct ToolWindowApplication
    {
        static aide::ApplicationConfig prepare()
        {
            aide::Application::disableLoggingToConsole();
            aide::Application::setApplicationName("aide_test");
            aide::Application::setOrganizationName("aide_company");
            return aide::ApplicationConfig{}.setEnabled(Feature::ToolWindows,
                                                        true);
        }

        ToolWindowApplication() { app.mainWindow()->setCentralWidget(central); }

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

        int numberOfArgs{1};
        // NOLINTNEXTLINE
        std::array<char*, 1> appName{{const_cast<char*>("aide_test")}};
        aide::Application app{numberOfArgs, appName.data(), prepare()};
        QLineEdit* central{new QLineEdit("central content")};
    };

    constexpr const char* PROJECT_LEVEL{"Test Project"};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId PROJECT{HierarchicalId(PROJECT_LEVEL)};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const QKeySequence ALT_1{Qt::ALT | Qt::Key_1};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId PROJECT_ACTIVATE{
        CONSTANTS().WINDOW_TOOL_WINDOWS.addLevel(PROJECT_LEVEL)};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const QKeySequence SHIFT_ESCAPE{Qt::SHIFT | Qt::Key_Escape};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId HIDE_ACTIVE{
        CONSTANTS()
            .MENU_WINDOW.addLevel("Active Tool Window")
            .addLevel("Hide Active Tool Window")};

    QLabel* visibleLabelWithText(const QWidget& window, const QString& text)
    {
        for (auto* label : window.findChildren<QLabel*>()) {
            if (label->isVisible() && label->text() == text) { return label; }
        }
        return nullptr;
    }

    // The Tool Window ID a spied signal carried. HierarchicalId has no
    // default constructor, so QVariant::value() can't return one.
    std::string signalledId(const QSignalSpy& spy, qsizetype emission)
    {
        const auto& argument = spy.at(emission).at(0);
        REQUIRE(argument.metaType() == QMetaType::fromType<HierarchicalId>());
        return static_cast<const HierarchicalId*>(argument.constData())->name();
    }

    QRect geometryIn(const QWidget& widget, const QWidget& window)
    {
        return {widget.mapTo(&window, QPoint{0, 0}), widget.size()};
    }

    QAbstractButton* hideButton(const QWidget& window, const HierarchicalId& id)
    {
        const auto name =
            QString("aide_hideToolWindow/%1").arg(id.name().c_str());
        for (auto* button : window.findChildren<QAbstractButton*>(name)) {
            if (button->isVisible()) { return button; }
        }
        return nullptr;
    }

    ToolWindowDescriptor project()
    {
        return ToolWindowDescriptor{PROJECT, "Project"};
    }
} // namespace

TEST_CASE("A factory creates Tool Window content only on first show",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ToolWindowApplication fixture;
    fixture.showMainWindow();
    int created{0};
    QPointer<QLabel> content;
    const bool registered =
        fixture.manager().registerToolWindow(project(), [&] {
            ++created;
            content = new QLabel("project content");
            return content.data();
        });
    const int createdBeforeShow = created;

    fixture.manager().show(PROJECT);
    fixture.manager().hide(PROJECT);
    fixture.manager().show(PROJECT);

    REQUIRE(registered);
    REQUIRE(createdBeforeShow == 0);
    REQUIRE(created == 1);
    REQUIRE(fixture.manager().isVisible(PROJECT));
    REQUIRE(fixture.mainWindow().isAncestorOf(content));
    REQUIRE(content->isVisible());
}

TEST_CASE("A Tool Window registered with a widget shows its title",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ToolWindowApplication fixture;
    auto* const content = new QLabel("project content");

    REQUIRE(fixture.manager().registerToolWindow(
        project().setInitiallyVisible(true), content));
    fixture.showMainWindow();

    REQUIRE(fixture.manager().isVisible(PROJECT));
    REQUIRE(content->isVisible());
    REQUIRE(visibleLabelWithText(fixture.mainWindow(), "Project") != nullptr);
}

TEST_CASE("The hide button of a Tool Window hides it", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ToolWindowApplication fixture;
    auto* const content = new QLabel("project content");
    fixture.manager().registerToolWindow(
        project().setInitiallyVisible(true).setDefaultShortcut(ALT_1), content);
    fixture.showMainWindow();
    const QSignalSpy hidden(&fixture.manager(),
                            SIGNAL(toolWindowHidden(aide::HierarchicalId)));

    auto* const button = hideButton(fixture.mainWindow(), PROJECT);
    REQUIRE(button != nullptr);
    REQUIRE(button->toolTip() ==
            QString("Hide (%1)")
                .arg(SHIFT_ESCAPE.toString(QKeySequence::NativeText)));
    button->click();

    REQUIRE_FALSE(fixture.manager().isVisible(PROJECT));
    REQUIRE_FALSE(content->isVisible());
    REQUIRE(hidden.count() == 1);
}

namespace
{
    // Tool Windows at five of the six places, registered out of order on
    // purpose: placement must not depend on it.
    struct PlacedToolWindows : ToolWindowApplication
    {
        PlacedToolWindows() { showMainWindow(); }

        QLabel* add(const char* name, ToolWindowAnchor anchor,
                    ToolWindowSplit split) const
        {
            auto* content = new QLabel(name);
            manager().registerToolWindow(
                ToolWindowDescriptor{HierarchicalId(name), name}
                    .setDefaultPlace(anchor, split)
                    .setInitiallyVisible(true),
                content);
            return content;
        }

        [[nodiscard]] QRect rect(const QWidget* widget) const
        {
            return geometryIn(*widget, mainWindow());
        }

        QLabel* bottomSecondary{add("Bottom 2", ToolWindowAnchor::Bottom,
                                    ToolWindowSplit::Secondary)};
        QLabel* leftSecondary{
            add("Left 2", ToolWindowAnchor::Left, ToolWindowSplit::Secondary)};
        QLabel* right{
            add("Right 1", ToolWindowAnchor::Right, ToolWindowSplit::Primary)};
        QLabel* leftPrimary{
            add("Left 1", ToolWindowAnchor::Left, ToolWindowSplit::Primary)};
        QLabel* bottomPrimary{add("Bottom 1", ToolWindowAnchor::Bottom,
                                  ToolWindowSplit::Primary)};
    };
} // namespace

TEST_CASE("Left Tool Windows show left of the central widget, primary on top",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const PlacedToolWindows fixture;
    const auto central = fixture.rect(fixture.central);

    REQUIRE(fixture.rect(fixture.leftPrimary).right() < central.left());
    REQUIRE(fixture.rect(fixture.leftSecondary).right() < central.left());
    REQUIRE(fixture.rect(fixture.leftPrimary).bottom() <
            fixture.rect(fixture.leftSecondary).top());
}

TEST_CASE("Right Tool Windows show right of the central widget",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const PlacedToolWindows fixture;

    REQUIRE(fixture.rect(fixture.right).left() >
            fixture.rect(fixture.central).right());
    REQUIRE(fixture.manager().anchor(HierarchicalId("Right 1")) ==
            ToolWindowAnchor::Right);
    REQUIRE(fixture.manager().split(HierarchicalId("Right 1")) ==
            ToolWindowSplit::Primary);
}

TEST_CASE("Bottom Tool Windows show below the central widget, primary left",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const PlacedToolWindows fixture;

    REQUIRE(fixture.rect(fixture.bottomPrimary).top() >
            fixture.rect(fixture.central).bottom());
    REQUIRE(fixture.rect(fixture.bottomPrimary).right() <
            fixture.rect(fixture.bottomSecondary).left());
    REQUIRE(fixture.manager().split(HierarchicalId("Bottom 2")) ==
            ToolWindowSplit::Secondary);
}

TEST_CASE("Showing a Tool Window hides the other one in its Split",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ToolWindowApplication fixture;
    const HierarchicalId structure{"Test Structure"};
    auto* const projectContent   = new QLabel("project");
    auto* const structureContent = new QLabel("structure");
    fixture.manager().registerToolWindow(project().setInitiallyVisible(true),
                                         projectContent);
    fixture.manager().registerToolWindow(
        ToolWindowDescriptor{structure, "Structure"}, structureContent);
    fixture.showMainWindow();
    const QSignalSpy hidden(&fixture.manager(),
                            SIGNAL(toolWindowHidden(aide::HierarchicalId)));

    fixture.manager().show(structure);

    REQUIRE(fixture.manager().isVisible(structure));
    REQUIRE_FALSE(fixture.manager().isVisible(PROJECT));
    REQUIRE(structureContent->isVisible());
    REQUIRE_FALSE(projectContent->isVisible());
    REQUIRE(hidden.count() == 1);
    REQUIRE(signalledId(hidden, 0) == PROJECT.name());
}

TEST_CASE("A Tool Window's activate action is in the Keymap", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ToolWindowApplication fixture;
    fixture.manager().registerToolWindow(project().setDefaultShortcut(ALT_1),
                                         new QLabel("project"));

    const auto& actions = fixture.app.actionRegistry()->actions();
    const auto it       = actions.find(PROJECT_ACTIVATE);

    REQUIRE(it != actions.end());
    REQUIRE(it->second.defaultKeySequences == QList<QKeySequence>{ALT_1});
    REQUIRE(it->second.action->text() == "Project");
}

namespace
{
    // An application with a hidden, focusable Project Tool Window that
    // Alt+1 activates.
    struct ActivatableProject : ToolWindowApplication
    {
        ActivatableProject()
        {
            manager().registerToolWindow(project().setDefaultShortcut(ALT_1),
                                         content);
            showMainWindow();
        }

        void pressAlt1() const
        {
            QTest::keyClick(&mainWindow(), Qt::Key_1, Qt::AltModifier);
        }

        QLineEdit* content{new QLineEdit};
    };
} // namespace

TEST_CASE("The activate shortcut shows and focuses a hidden Tool Window",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ActivatableProject fixture;
    const QSignalSpy activeChanged(&fixture.manager(),
                                   SIGNAL(activeToolWindowChanged()));

    fixture.pressAlt1();

    REQUIRE(fixture.manager().isVisible(PROJECT));
    REQUIRE(fixture.content->hasFocus());
    REQUIRE(fixture.manager().activeToolWindow() == PROJECT);
    REQUIRE(activeChanged.count() == 1);
}

TEST_CASE("The activate shortcut focuses a visible Tool Window",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ActivatableProject fixture;
    fixture.manager().show(PROJECT);
    fixture.central->setFocus();

    fixture.pressAlt1();

    REQUIRE(fixture.manager().isVisible(PROJECT));
    REQUIRE(fixture.content->hasFocus());
}

TEST_CASE("The activate shortcut hides a focused Tool Window", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ActivatableProject fixture;
    fixture.pressAlt1();
    const QSignalSpy activeChanged(&fixture.manager(),
                                   SIGNAL(activeToolWindowChanged()));

    fixture.pressAlt1();

    REQUIRE_FALSE(fixture.manager().isVisible(PROJECT));
    REQUIRE_FALSE(fixture.content->isVisible());
    REQUIRE_FALSE(fixture.manager().activeToolWindow().has_value());
    REQUIRE(activeChanged.count() == 1);
}

TEST_CASE("Focusing a Tool Window makes it the Active Tool Window",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ToolWindowApplication fixture;
    const HierarchicalId log{"Test Log"};
    auto* const logContent = new QLineEdit;
    fixture.manager().registerToolWindow(project().setInitiallyVisible(true),
                                         new QLineEdit);
    fixture.manager().registerToolWindow(
        ToolWindowDescriptor{log, "Log"}
            .setDefaultPlace(ToolWindowAnchor::Bottom, ToolWindowSplit::Primary)
            .setInitiallyVisible(true),
        logContent);
    fixture.showMainWindow();
    fixture.manager().activate(PROJECT);
    const QSignalSpy activeChanged(&fixture.manager(),
                                   SIGNAL(activeToolWindowChanged()));

    logContent->setFocus();
    REQUIRE(fixture.manager().activeToolWindow() == log);

    // Focus leaving the Tool Windows keeps the last one active.
    fixture.central->setFocus();
    REQUIRE(fixture.manager().activeToolWindow() == log);
    REQUIRE(activeChanged.count() == 1);
}

TEST_CASE("Unregistering a Tool Window destroys its content and action",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ToolWindowApplication fixture;
    const QPointer<QLabel> content{new QLabel("project")};
    fixture.manager().registerToolWindow(project().setInitiallyVisible(true),
                                         content);
    fixture.showMainWindow();
    const QSignalSpy hidden(&fixture.manager(),
                            SIGNAL(toolWindowHidden(aide::HierarchicalId)));

    REQUIRE(fixture.manager().unregisterToolWindow(PROJECT));
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    REQUIRE(content.isNull());
    REQUIRE_FALSE(fixture.manager().isRegistered(PROJECT));
    REQUIRE_FALSE(fixture.manager().isVisible(PROJECT));
    REQUIRE(fixture.manager().toolWindows().empty());
    REQUIRE_FALSE(
        fixture.app.actionRegistry()->actions().contains(PROJECT_ACTIVATE));
    REQUIRE(hidden.count() == 1);
}

TEST_CASE("Registering an ID again restores its last place and visibility",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ToolWindowApplication fixture;
    const auto descriptor = project().setDefaultPlace(
        ToolWindowAnchor::Right, ToolWindowSplit::Secondary);
    fixture.manager().registerToolWindow(descriptor, new QLabel("first"));
    fixture.manager().show(PROJECT);
    fixture.manager().unregisterToolWindow(PROJECT);

    // The defaults now say Left/Primary and hidden; the remembered state wins.
    auto* const content = new QLabel("second");
    REQUIRE(fixture.manager().registerToolWindow(project(), content));
    fixture.showMainWindow();

    REQUIRE(fixture.manager().anchor(PROJECT) == ToolWindowAnchor::Right);
    REQUIRE(fixture.manager().split(PROJECT) == ToolWindowSplit::Secondary);
    REQUIRE(fixture.manager().isVisible(PROJECT));
    REQUIRE(content->isVisible());
    REQUIRE(geometryIn(*content, fixture.mainWindow()).left() >
            geometryIn(*fixture.central, fixture.mainWindow()).right());
}

TEST_CASE("An ID can be registered only once", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ToolWindowApplication fixture;
    const QPointer<QLabel> second{new QLabel("second")};
    fixture.manager().registerToolWindow(project(), new QLabel("first"));

    REQUIRE_FALSE(fixture.manager().registerToolWindow(project(), second));
    REQUIRE(second.isNull());
    REQUIRE(fixture.manager().toolWindows().size() == 1);
}

TEST_CASE("Without the Tool Windows feature no Tool Window is registered",
          "[Application]")
{
    aide::Application::disableLoggingToConsole();
    aide::Application::setApplicationName("aide_test");
    aide::Application::setOrganizationName("aide_company");
    int numberOfArgs{1};
    // NOLINTNEXTLINE
    std::array<char*, 1> appName{{const_cast<char*>("aide_test")}};
    const aide::Application app{numberOfArgs, appName.data()};
    int created{0};

    REQUIRE_FALSE(app.toolWindowManager().registerToolWindow(project(), [&] {
        ++created;
        return new QLabel("project");
    }));
    app.toolWindowManager().show(PROJECT);

    REQUIRE(created == 0);
    REQUIRE_FALSE(app.toolWindowManager().isRegistered(PROJECT));
    REQUIRE_FALSE(app.actionRegistry()->actions().contains(PROJECT_ACTIVATE));
}

TEST_CASE(
    "The hide button's tooltip follows Hide Active Tool Window's "
    "shortcut in the Keymap",
    "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ToolWindowApplication fixture;
    fixture.manager().registerToolWindow(
        project().setInitiallyVisible(true).setDefaultShortcut(ALT_1),
        new QLabel("project"));
    fixture.showMainWindow();
    const QKeySequence userShortcut{Qt::CTRL | Qt::SHIFT | Qt::Key_P};

    fixture.app.actionRegistry()->modifyShortcutsForAction(HIDE_ACTIVE,
                                                           {userShortcut});
    const auto changedToolTip =
        hideButton(fixture.mainWindow(), PROJECT)->toolTip();
    fixture.app.actionRegistry()->modifyShortcutsForAction(HIDE_ACTIVE, {});
    const auto removedToolTip =
        hideButton(fixture.mainWindow(), PROJECT)->toolTip();
    // Back to the default, so the persisted Keymap entry doesn't leak.
    fixture.app.actionRegistry()->modifyShortcutsForAction(HIDE_ACTIVE,
                                                           {SHIFT_ESCAPE});

    REQUIRE(changedToolTip ==
            QString("Hide (%1)")
                .arg(userShortcut.toString(QKeySequence::NativeText)));
    REQUIRE(removedToolTip == "Hide");
}

TEST_CASE("A Tool Window starts with its initial size", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    constexpr int windowWidth{1000};
    constexpr int windowHeight{700};
    constexpr int initialWidth{321};
    const ToolWindowApplication fixture;
    fixture.mainWindow().resize(windowWidth, windowHeight);
    auto* const content = new QLabel("project");
    fixture.manager().registerToolWindow(
        project().setInitiallyVisible(true).setInitialSize(initialWidth),
        content);

    fixture.showMainWindow();

    // The content sits inside the dock widget's frame, so allow a few pixels.
    constexpr int frameTolerance{8};
    REQUIRE(QTest::qWaitFor([&] {
        return std::abs(content->width() - initialWidth) <= frameTolerance;
    }));
}
