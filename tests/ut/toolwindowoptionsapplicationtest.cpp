#include <algorithm>
#include <array>
#include <functional>
#include <memory>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QContextMenuEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPointer>
#include <QStringList>
#include <QTest>
#include <QTimer>
#include <QUrl>

#include <aide/application.hpp>
#include <aide/applicationconfig.hpp>
#include <aide/helptopicid.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/mainwindowinterface.hpp>
#include <aide/menucontainerinterface.hpp>
#include <aide/toolwindowdescriptor.hpp>
#include <aide/toolwindowmanagerinterface.hpp>

#include "mockurllauncher.hpp"
#include "toolwindowtestfixture.hpp"

using aide::HelpTopicId;
using aide::HierarchicalId;
using aide::ToolWindowAnchor;
using aide::ToolWindowDescriptor;
using aide::ToolWindowSplit;

namespace
{
    using aide::test::entry;
    using aide::test::OpenedMenu;
    using aide::test::openMenu;
    using aide::test::openOptionsMenu;
    using aide::test::optionsButton;
    using aide::test::visibleButton;

    // An Application with Tool Windows on, opening URLs through a mock
    // launcher; help is active unless the constructor is told otherwise.
    struct HelpToolWindowApplication : aide::test::ToolWindowTestApplication
    {
        static aide::ApplicationConfig prepareHelp(bool helpActive)
        {
            auto config = prepare();
            if (helpActive) { config.setHelpBaseUrl(QUrl("https://x/help")); }
            return config;
        }

        explicit HelpToolWindowApplication(bool helpActive = true)
            : ToolWindowTestApplication{prepareHelp(helpActive),
                                        {.mockLauncher = true}}
        {
            app.mainWindow()->setCentralWidget(central);
        }

        QLineEdit* central{new QLineEdit("central content")};
    };

    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HierarchicalId PROJECT{HierarchicalId("Test Project")};
    // NOLINTNEXTLINE(cert-err58-cpp,bugprone-throwing-static-initialization)
    const HelpTopicId PROJECT_TOPIC{"project-window"};

    ToolWindowDescriptor project()
    {
        return ToolWindowDescriptor{PROJECT, "Project"};
    }

    // ADS elides a tab title that does not fit (e.g. "Proj…", depending on
    // the platform's font) and keeps the full title in its tooltip.
    QLabel* visibleLabelWithText(const QWidget& window, const QString& text)
    {
        for (auto* label : window.findChildren<QLabel*>()) {
            if (label->isVisible() &&
                (label->text() == text || label->toolTip() == text)) {
                return label;
            }
        }
        return nullptr;
    }

    // Opens the menu a right-click on the title in the title bar opens.
    OpenedMenu openTitleContextMenu(const QWidget& window, const QString& title)
    {
        auto* const label = visibleLabelWithText(window, title);
        REQUIRE(label != nullptr);
        return openMenu([label] {
            const QPoint pos{1, 1};
            QContextMenuEvent event{QContextMenuEvent::Mouse, pos,
                                    label->mapToGlobal(pos)};
            QApplication::sendEvent(label, &event);
        });
    }

    // Triggers the options-menu entry @p text of @p id, inside the submenu
    // @p submenu if that is not empty.
    void triggerOptionsEntry(const QWidget& window, const HierarchicalId& id,
                             const QString& submenu, const QString& text)
    {
        const auto opened = openOptionsMenu(window, id);
        REQUIRE(opened.menu != nullptr);
        const QMenu* menu = opened.menu;
        if (!submenu.isEmpty()) {
            const auto* const parent = entry(*menu, submenu);
            REQUIRE(parent != nullptr);
            menu = parent->menu();
            REQUIRE(menu != nullptr);
        }
        auto* const action = entry(*menu, text);
        REQUIRE(action != nullptr);
        action->trigger();
    }
} // namespace

TEST_CASE("Declared Help Topics include the Tool Windows' topics",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const HelpToolWindowApplication fixture;
    fixture.manager().registerToolWindow(project().setHelpTopic(PROJECT_TOPIC),
                                         new QLabel("project"));

    const auto topics = fixture.app.declaredHelpTopics();

    REQUIRE(std::ranges::find(topics, PROJECT_TOPIC) != topics.end());
}

TEST_CASE("Context Help inside a Tool Window opens its Help Topic",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const HelpToolWindowApplication fixture;
    auto* const content = new QLineEdit;
    fixture.manager().registerToolWindow(
        project().setHelpTopic(PROJECT_TOPIC).setInitiallyVisible(true),
        content);
    fixture.showMainWindow();
    content->setFocus();

    QTest::keySequence(content, QKeySequence(QKeySequence::HelpContents));

    REQUIRE(fixture.launcher->lastRequestedUrl ==
            std::string("https://x/help/project-window/"));
}

TEST_CASE("The options button and a title right-click open the same menu",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const HelpToolWindowApplication fixture;
    fixture.manager().registerToolWindow(project().setInitiallyVisible(true),
                                         new QLabel("project"));
    fixture.showMainWindow();

    const auto* const button = optionsButton(fixture.mainWindow(), PROJECT);
    REQUIRE(button != nullptr);
    REQUIRE(button->toolTip() == "Options");

    const auto fromButton = openOptionsMenu(fixture.mainWindow(), PROJECT);
    const auto fromTitle =
        openTitleContextMenu(fixture.mainWindow(), "Project");

    REQUIRE(fromButton.menu != nullptr);
    REQUIRE(fromButton.menu == fromTitle.menu);
    REQUIRE(fromButton.entries.contains("Move To"));
    REQUIRE(fromButton.entries == fromTitle.entries);
}

TEST_CASE("Client title actions are buttons before the options button",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const HelpToolWindowApplication fixture;
    fixture.manager().registerToolWindow(project().setInitiallyVisible(true),
                                         new QLabel("project"));
    auto* const refresh = new QAction("Refresh");
    refresh->setObjectName("test_refresh");
    int triggered{0};
    QObject::connect(refresh, &QAction::triggered, refresh,
                     [&triggered] { ++triggered; });

    REQUIRE(fixture.manager().addTitleAction(PROJECT, refresh));
    fixture.showMainWindow();

    auto* const button = visibleButton(fixture.mainWindow(), "test_refresh");
    REQUIRE(button != nullptr);
    REQUIRE(button->toolTip() == "Refresh");
    REQUIRE(button->x() < optionsButton(fixture.mainWindow(), PROJECT)->x());
    button->click();
    REQUIRE(triggered == 1);
}

namespace
{
    // Whether a style sheet that applies to @p button, its own or one of
    // its ancestors', hides Qt's menu indicator arrow on tool buttons.
    bool hidesMenuIndicator(const QWidget& button)
    {
        for (const auto* widget = &button; widget != nullptr;
             widget             = widget->parentWidget()) {
            const auto sheet = widget->styleSheet();
            if (sheet.contains("QToolButton::menu-indicator") &&
                sheet.contains("image: none")) {
                return true;
            }
        }
        return false;
    }
} // namespace

TEST_CASE("Title bar buttons with menus show no menu indicator",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const auto mode = GENERATE(aide::ToolWindowViewMode::DockPinned,
                               aide::ToolWindowViewMode::Float);
    const HelpToolWindowApplication fixture;
    fixture.manager().registerToolWindow(project().setInitiallyVisible(true),
                                         new QLabel("project"));
    auto* const filter = new QAction("Filter");
    filter->setObjectName("test_filter");
    auto* const filterMenu = new QMenu;
    QObject::connect(filter, &QObject::destroyed, filterMenu,
                     &QObject::deleteLater);
    filterMenu->addAction("Errors only");
    filter->setMenu(filterMenu);
    REQUIRE(fixture.manager().addTitleAction(PROJECT, filter));
    fixture.showMainWindow();

    fixture.manager().setViewMode(PROJECT, mode);

    // A Float window is parented to the main window's dock manager.
    QAbstractButton* client{nullptr};
    QAbstractButton* options{nullptr};
    REQUIRE(QTest::qWaitFor([&] {
        client  = visibleButton(fixture.mainWindow(), "test_filter");
        options = optionsButton(fixture.mainWindow(), PROJECT);
        return client != nullptr && options != nullptr;
    }));
    REQUIRE(hidesMenuIndicator(*options));
    REQUIRE(hidesMenuIndicator(*client));
}

TEST_CASE("A title action for an unregistered Tool Window is deleted",
          "[Application]")
{
    const HelpToolWindowApplication fixture;
    const QPointer<QAction> action{new QAction("Refresh")};

    REQUIRE_FALSE(fixture.manager().addTitleAction(PROJECT, action));
    REQUIRE(action.isNull());
    REQUIRE(fixture.manager().optionsMenu(PROJECT) == nullptr);
}

TEST_CASE("Client options-menu entries come first, above a separator",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const HelpToolWindowApplication fixture;
    fixture.manager().registerToolWindow(project().setInitiallyVisible(true),
                                         new QLabel("project"));
    const auto* const container = fixture.manager().optionsMenu(PROJECT);
    REQUIRE(container != nullptr);
    container->menu()->addAction("Collapse All");
    container->menu()->addAction("Expand All");
    fixture.showMainWindow();

    const auto opened = openOptionsMenu(fixture.mainWindow(), PROJECT);

    REQUIRE(opened.entries.size() > 3);
    REQUIRE(opened.entries.mid(0, 3) ==
            QStringList{"Collapse All", "Expand All", QString{}});
}

TEST_CASE("Move To offers the other five places", "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const HelpToolWindowApplication fixture;
    fixture.manager().registerToolWindow(project().setInitiallyVisible(true),
                                         new QLabel("project"));
    fixture.showMainWindow();
    const auto opened = openOptionsMenu(fixture.mainWindow(), PROJECT);
    REQUIRE(opened.menu != nullptr);
    const auto* const moveTo = entry(*opened.menu, "Move To");
    REQUIRE(moveTo != nullptr);
    REQUIRE(moveTo->menu() != nullptr);

    QStringList places;
    for (const auto* place : moveTo->menu()->actions()) {
        places << place->text();
    }

    REQUIRE(places == QStringList{"Left Bottom", "Right Top", "Right Bottom",
                                  "Bottom Left", "Bottom Right"});
}

TEST_CASE("Move To moves the Tool Window and hides the one already there",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const HelpToolWindowApplication fixture;
    const HierarchicalId structure{"Test Structure"};
    auto* const content = new QLabel("project");
    fixture.manager().registerToolWindow(project().setInitiallyVisible(true),
                                         content);
    fixture.manager().registerToolWindow(
        ToolWindowDescriptor{structure, "Structure"}
            .setDefaultPlace(ToolWindowAnchor::Right,
                             ToolWindowSplit::Secondary)
            .setInitiallyVisible(true),
        new QLabel("structure"));
    fixture.showMainWindow();

    triggerOptionsEntry(fixture.mainWindow(), PROJECT, "Move To",
                        "Right Bottom");

    REQUIRE(fixture.manager().anchor(PROJECT) == ToolWindowAnchor::Right);
    REQUIRE(fixture.manager().split(PROJECT) == ToolWindowSplit::Secondary);
    REQUIRE(fixture.manager().isVisible(PROJECT));
    REQUIRE_FALSE(fixture.manager().isVisible(structure));
    REQUIRE(QTest::qWaitFor([&] { return content->isVisible(); }));
    REQUIRE(content->mapTo(&fixture.mainWindow(), QPoint{0, 0}).x() >
            fixture.central->mapTo(&fixture.mainWindow(), QPoint{0, 0}).x());
}

TEST_CASE("moveTo() moves a hidden Tool Window without showing it",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const HelpToolWindowApplication fixture;
    fixture.manager().registerToolWindow(project(), new QLabel("project"));

    fixture.manager().moveTo(PROJECT, ToolWindowAnchor::Bottom,
                             ToolWindowSplit::Secondary);

    REQUIRE(fixture.manager().anchor(PROJECT) == ToolWindowAnchor::Bottom);
    REQUIRE(fixture.manager().split(PROJECT) == ToolWindowSplit::Secondary);
    REQUIRE_FALSE(fixture.manager().isVisible(PROJECT));
}

TEST_CASE("place() and moveTo() take a Tool Window's place as one value",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const HelpToolWindowApplication fixture;
    fixture.manager().registerToolWindow(project(), new QLabel("project"));
    const aide::ToolWindowPlace rightBottom{
        .anchor = ToolWindowAnchor::Right,
        .split  = ToolWindowSplit::Secondary};
    REQUIRE(fixture.manager().place(PROJECT) ==
            aide::ToolWindowPlace{.anchor = ToolWindowAnchor::Left,
                                  .split  = ToolWindowSplit::Primary});

    fixture.manager().moveTo(PROJECT, rightBottom);

    REQUIRE(fixture.manager().place(PROJECT) == rightBottom);
    REQUIRE(fixture.manager().anchor(PROJECT) == ToolWindowAnchor::Right);
    REQUIRE_FALSE(fixture.manager().place(HierarchicalId("Unknown")));
}

TEST_CASE("Moving a hidden Tool Window moves its Tool Window Bar button",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const HelpToolWindowApplication fixture;
    fixture.manager().registerToolWindow(project(), new QLabel("project"));

    fixture.manager().moveTo(PROJECT, ToolWindowAnchor::Right,
                             ToolWindowSplit::Primary);

    const auto* const rightBar =
        fixture.mainWindow().findChild<QWidget*>("aide_toolWindowBar/Right");
    const auto* const button = fixture.mainWindow().findChild<QWidget*>(
        QString("aide_toolWindowBarButton/%1").arg(PROJECT.name().c_str()));
    REQUIRE(rightBar != nullptr);
    REQUIRE(button != nullptr);
    REQUIRE(rightBar->isAncestorOf(button));
}

TEST_CASE("Help in the options menu opens the Tool Window's Help Topic",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const HelpToolWindowApplication fixture;
    fixture.manager().registerToolWindow(
        project().setHelpTopic(PROJECT_TOPIC).setInitiallyVisible(true),
        new QLabel("project"));
    fixture.showMainWindow();

    triggerOptionsEntry(fixture.mainWindow(), PROJECT, {}, "Help");

    REQUIRE(fixture.launcher->lastRequestedUrl ==
            std::string("https://x/help/project-window/"));
}

TEST_CASE("The options menu offers no Help without a Help Topic",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const HelpToolWindowApplication fixture;
    fixture.manager().registerToolWindow(project().setInitiallyVisible(true),
                                         new QLabel("project"));
    fixture.showMainWindow();

    const auto opened = openOptionsMenu(fixture.mainWindow(), PROJECT);

    REQUIRE(opened.entries.contains("Move To"));
    REQUIRE_FALSE(opened.entries.contains("Help"));
}

TEST_CASE("The options menu offers no Help while help is inactive",
          "[Application]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();
    const HelpToolWindowApplication fixture{false};
    fixture.manager().registerToolWindow(
        project().setHelpTopic(PROJECT_TOPIC).setInitiallyVisible(true),
        new QLabel("project"));
    fixture.showMainWindow();

    const auto opened = openOptionsMenu(fixture.mainWindow(), PROJECT);

    REQUIRE(opened.entries.contains("Move To"));
    REQUIRE_FALSE(opened.entries.contains("Help"));
}
