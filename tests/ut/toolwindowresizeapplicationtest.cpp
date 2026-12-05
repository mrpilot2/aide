#include <array>
#include <optional>

#include <catch2/catch_test_macros.hpp>

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QCoreApplication>
#include <QKeySequence>
#include <QLineEdit>
#include <QList>
#include <QMenu>
#include <QPlainTextEdit>
#include <QPointer>
#include <QStringList>
#include <QTest>
#include <QTimer>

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
using Feature   = aide::ApplicationConfig::Feature;
using Shortcuts = QList<QKeySequence>;

namespace
{
    constexpr int WINDOW_WIDTH{1000};
    constexpr int WINDOW_HEIGHT{800};
    constexpr int INITIAL_SIZE{200};

    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId PROJECT{HierarchicalId("Test Project")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId NOTES{HierarchicalId("Test Notes")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId LOG{HierarchicalId("Test Log")};

    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId ACTIVE_TOOL_WINDOW{
        CONSTANTS().MENU_WINDOW.addLevel("Active Tool Window")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId RESIZE{ACTIVE_TOOL_WINDOW.addLevel("Resize")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId STRETCH_LEFT{RESIZE.addLevel("Stretch to Left")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId STRETCH_RIGHT{RESIZE.addLevel("Stretch to Right")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId STRETCH_TOP{RESIZE.addLevel("Stretch to Top")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId STRETCH_BOTTOM{RESIZE.addLevel("Stretch to Bottom")};

    // An Application with Tool Windows on and three visible Tool Windows:
    // Project (Left Top), Notes (Right Top) and Log (Bottom Left), each
    // holding a text edit that fills it and starting at INITIAL_SIZE.
    struct ResizeApplication
    {
        static aide::ApplicationConfig prepare()
        {
            aide::Application::disableLoggingToConsole();
            aide::Application::setApplicationName("aide_test");
            aide::Application::setOrganizationName("aide_company");
            return aide::ApplicationConfig{}.setEnabled(Feature::ToolWindows,
                                                        true);
        }

        ResizeApplication()
            : app{numberOfArgs, appName.data(), prepare()}
        {
            app.mainWindow()->setCentralWidget(central);
            app.mainWindow()->resize(WINDOW_WIDTH, WINDOW_HEIGHT);
            add(PROJECT, "Project", ToolWindowAnchor::Left, project);
            add(NOTES, "Notes", ToolWindowAnchor::Right, notes);
            add(LOG, "Log", ToolWindowAnchor::Bottom, log);
            app.mainWindow()->show();
            app.mainWindow()->activateWindow();
            REQUIRE(QTest::qWaitForWindowActive(app.mainWindow().get()));
            // The initial sizes are applied once the layout settled.
            REQUIRE(QTest::qWaitFor([this] {
                return project->width() < WINDOW_WIDTH / 2 &&
                       log->height() < WINDOW_HEIGHT / 2;
            }));
            QCoreApplication::processEvents();
        }

        void add(const HierarchicalId& id, const QString& title,
                 ToolWindowAnchor anchor, QWidget* content) const
        {
            manager().registerToolWindow(
                ToolWindowDescriptor{id, title}
                    .setDefaultPlace(anchor, ToolWindowSplit::Primary)
                    .setInitiallyVisible(true)
                    .setInitialSize(INITIAL_SIZE),
                content);
        }

        [[nodiscard]] aide::ToolWindowManagerInterface& manager() const
        {
            return app.toolWindowManager();
        }

        [[nodiscard]] QAction* action(const HierarchicalId& id) const
        {
            auto* const found =
                app.actionRegistry()->action(id).value_or(nullptr);
            REQUIRE(found != nullptr);
            return found;
        }

        // Triggers @p id and lets the layout settle.
        void trigger(const HierarchicalId& id) const
        {
            action(id)->trigger();
            QCoreApplication::processEvents();
        }

        int numberOfArgs{1};
        // NOLINTNEXTLINE
        std::array<char*, 1> appName{{const_cast<char*>("aide_test")}};
        aide::Application app;
        QLineEdit* central{new QLineEdit("central content")};
        QPlainTextEdit* project{new QPlainTextEdit};
        QPlainTextEdit* notes{new QPlainTextEdit};
        QPlainTextEdit* log{new QPlainTextEdit};
    };
} // namespace

TEST_CASE("Stretch to Right widens the active left Tool Window",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ResizeApplication fixture;
    fixture.project->setFocus();
    const int before = fixture.project->width();

    fixture.trigger(STRETCH_RIGHT);

    REQUIRE(fixture.project->width() > before);
}

TEST_CASE("Stretch to Left narrows the active left Tool Window",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ResizeApplication fixture;
    fixture.project->setFocus();
    const int before = fixture.project->width();

    fixture.trigger(STRETCH_LEFT);

    REQUIRE(fixture.project->width() < before);
}

TEST_CASE("Stretch to Left widens the active right Tool Window",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ResizeApplication fixture;
    fixture.notes->setFocus();
    const int before = fixture.notes->width();

    fixture.trigger(STRETCH_LEFT);

    REQUIRE(fixture.notes->width() > before);
}

TEST_CASE("Stretch to Top and Bottom resize the active bottom Tool Window",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ResizeApplication fixture;
    fixture.log->setFocus();
    const int before = fixture.log->height();

    fixture.trigger(STRETCH_TOP);
    const int higher = fixture.log->height();
    fixture.trigger(STRETCH_BOTTOM);

    REQUIRE(higher > before);
    REQUIRE(fixture.log->height() < higher);
}

TEST_CASE("Stretching along the Anchor leaves a lone side Tool Window as it is",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ResizeApplication fixture;
    fixture.project->setFocus();
    const int width  = fixture.project->width();
    const int height = fixture.project->height();
    const int log    = fixture.log->height();

    fixture.trigger(STRETCH_TOP);

    REQUIRE(fixture.project->width() == width);
    REQUIRE(fixture.project->height() == height);
    REQUIRE(fixture.log->height() == log);
}

namespace
{
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const std::array STRETCHES{STRETCH_LEFT, STRETCH_RIGHT, STRETCH_TOP,
                               STRETCH_BOTTOM};
} // namespace

TEST_CASE("Resize commands are disabled without an Active Tool Window",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ResizeApplication fixture;
    fixture.central->setFocus();
    for (const auto& id : STRETCHES) {
        REQUIRE_FALSE(fixture.action(id)->isEnabled());
    }

    fixture.log->setFocus();

    for (const auto& id : STRETCHES) {
        REQUIRE(fixture.action(id)->isEnabled());
    }
}

namespace
{
    // The default shortcuts of action @p id; nothing if it isn't registered.
    std::optional<Shortcuts> defaultShortcuts(const ResizeApplication& fixture,
                                              const HierarchicalId& id)
    {
        const auto& actions = fixture.app.actionRegistry()->actions();
        const auto it       = actions.find(id);
        if (it == actions.end()) { return {}; }
        return it->second.defaultKeySequences;
    }
} // namespace

TEST_CASE("Resize commands are in the Keymap with Ctrl+Shift+arrow shortcuts",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ResizeApplication fixture;

    REQUIRE(defaultShortcuts(fixture, STRETCH_LEFT) ==
            Shortcuts{QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Left)});
    REQUIRE(defaultShortcuts(fixture, STRETCH_RIGHT) ==
            Shortcuts{QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Right)});
    REQUIRE(defaultShortcuts(fixture, STRETCH_TOP) ==
            Shortcuts{QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Up)});
    REQUIRE(defaultShortcuts(fixture, STRETCH_BOTTOM) ==
            Shortcuts{QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Down)});
}

namespace
{
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId MAXIMIZE{
        ACTIVE_TOOL_WINDOW.addLevel("Maximize Tool Window")};
} // namespace

TEST_CASE(
    "Maximize Tool Window gives the active Tool Window the space of "
    "the others",
    "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    // How much of the window the others keep depends on the platform's
    // minimum sizes, so only the direction of every change is checked.
    const ResizeApplication fixture;
    fixture.project->setFocus();
    const QSize project = fixture.project->size();
    const int notes     = fixture.notes->width();
    const int central   = fixture.central->width();
    const int log       = fixture.log->height();

    fixture.trigger(MAXIMIZE);

    REQUIRE(fixture.project->width() > project.width());
    REQUIRE(fixture.project->height() > project.height());
    REQUIRE(fixture.notes->width() < notes);
    REQUIRE(fixture.central->width() < central);
    REQUIRE(fixture.log->height() < log);
}

TEST_CASE("Maximize Tool Window again restores the previous size",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ResizeApplication fixture;
    fixture.log->setFocus();
    const int width   = fixture.log->width();
    const int height  = fixture.log->height();
    const int project = fixture.project->width();

    fixture.trigger(MAXIMIZE);
    REQUIRE(fixture.log->height() > height);
    fixture.trigger(MAXIMIZE);

    REQUIRE(fixture.log->width() == width);
    REQUIRE(fixture.log->height() == height);
    REQUIRE(fixture.project->width() == project);
}

TEST_CASE("Hiding a maximized Tool Window restores its previous size",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ResizeApplication fixture;
    fixture.project->setFocus();
    const int width = fixture.project->width();
    fixture.trigger(MAXIMIZE);

    fixture.manager().hide(PROJECT);
    fixture.manager().show(PROJECT);

    REQUIRE(QTest::qWaitFor([&] { return fixture.project->width() == width; }));
}

TEST_CASE("Applying a layout ends Maximize", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const QString layout{"Resize test layout"};
    const ResizeApplication fixture;
    REQUIRE(fixture.manager().saveLayoutAs(layout));
    fixture.project->setFocus();
    const int width = fixture.project->width();
    fixture.trigger(MAXIMIZE);

    fixture.manager().applyLayout(layout);
    const bool restored =
        QTest::qWaitFor([&] { return fixture.project->width() == width; });
    fixture.project->setFocus();
    fixture.trigger(MAXIMIZE);
    const int maximized = fixture.project->width();
    fixture.manager().deleteLayout(layout);

    REQUIRE(restored);
    // Maximizes again instead of restoring a size from before the layout.
    REQUIRE(maximized > width);
}

TEST_CASE("Maximize Tool Window is disabled without an Active Tool Window",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ResizeApplication fixture;
    fixture.central->setFocus();
    REQUIRE_FALSE(fixture.action(MAXIMIZE)->isEnabled());

    fixture.notes->setFocus();

    REQUIRE(fixture.action(MAXIMIZE)->isEnabled());
}

TEST_CASE("Maximize Tool Window is in the Keymap with Ctrl+Shift+'",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ResizeApplication fixture;

    REQUIRE(defaultShortcuts(fixture, MAXIMIZE) ==
            Shortcuts{QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Apostrophe)});
}

namespace
{
    // The options menu of the visible Tool Window @p id as the "⋮" button
    // opened it, closed again so its entries can be checked.
    QPointer<QMenu> openOptionsMenu(const QWidget& window,
                                    const HierarchicalId& id)
    {
        QAbstractButton* options{nullptr};
        for (auto* button : window.findChildren<QAbstractButton*>(
                 QString("aide_toolWindowOptions/%1").arg(id.name().c_str()))) {
            if (button->isVisible()) { options = button; }
        }
        REQUIRE(options != nullptr);

        QPointer<QMenu> opened;
        QTimer timer;
        timer.setInterval(0);
        QObject::connect(&timer, &QTimer::timeout, &timer, [&] {
            auto* menu =
                qobject_cast<QMenu*>(QApplication::activePopupWidget());
            if (menu == nullptr) { return; }
            opened = menu;
            timer.stop();
            menu->close();
        });
        timer.start();
        options->click();
        REQUIRE(QTest::qWaitFor([&] { return opened != nullptr; }));
        return opened;
    }

    QStringList entries(const QMenu& menu)
    {
        QStringList texts;
        for (const auto* action : menu.actions()) {
            texts << (action->isSeparator() ? QString{} : action->text());
        }
        return texts;
    }

    QAction* actionWithText(const QMenu& menu, const QString& text)
    {
        for (auto* action : menu.actions()) {
            if (action->text() == text) { return action; }
        }
        return nullptr;
    }

    QMenu* optionsResizeMenu(const ResizeApplication& fixture,
                             const HierarchicalId& id)
    {
        const auto options = openOptionsMenu(*fixture.app.mainWindow(), id);
        REQUIRE(options != nullptr);
        const auto* const resize = actionWithText(*options, "Resize");
        REQUIRE(resize != nullptr);
        return resize->menu();
    }
} // namespace

TEST_CASE("The options menu offers Resize after Move To", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ResizeApplication fixture;
    const auto options = openOptionsMenu(*fixture.app.mainWindow(), PROJECT);
    REQUIRE(options != nullptr);

    const auto texts  = entries(*options);
    const auto moveTo = texts.indexOf("Move To");

    REQUIRE(moveTo >= 0);
    REQUIRE(texts.mid(moveTo, 3) ==
            QStringList{"Move To", "Resize", "Remove from Sidebar"});
}

TEST_CASE("The options menu's Resize shows the Window menu's shortcuts",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ResizeApplication fixture;
    const QKeySequence custom{Qt::ALT | Qt::Key_Right};
    fixture.app.actionRegistry()->modifyShortcutsForAction(STRETCH_RIGHT,
                                                           {custom});

    const auto* const resize = optionsResizeMenu(fixture, PROJECT);
    REQUIRE(resize != nullptr);
    const auto texts        = entries(*resize);
    const auto* const right = actionWithText(*resize, "Stretch to Right");
    const auto rightShortcut =
        right != nullptr ? right->shortcut() : QKeySequence{};
    const auto* const left = actionWithText(*resize, "Stretch to Left");
    const auto leftShortcut =
        left != nullptr ? left->shortcut() : QKeySequence{};
    // Puts the default back, so it doesn't stay in the stored Keymap.
    fixture.app.actionRegistry()->modifyShortcutsForAction(
        STRETCH_RIGHT, {QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Right)});

    REQUIRE(texts == QStringList{"Stretch to Left", "Stretch to Right",
                                 "Stretch to Top", "Stretch to Bottom"});
    REQUIRE(rightShortcut == custom);
    REQUIRE(leftShortcut == QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Left));
}

TEST_CASE("The options menu's Resize acts on its own Tool Window",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ResizeApplication fixture;
    fixture.log->setFocus();
    const int project  = fixture.project->width();
    const int log      = fixture.log->height();
    auto* const resize = optionsResizeMenu(fixture, PROJECT);
    REQUIRE(resize != nullptr);
    auto* const right = actionWithText(*resize, "Stretch to Right");
    REQUIRE(right != nullptr);

    right->trigger();
    QCoreApplication::processEvents();

    REQUIRE(fixture.project->width() > project);
    REQUIRE(fixture.log->height() == log);
}
