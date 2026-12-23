#include <memory>

#include <catch2/catch_test_macros.hpp>

#include <QAction>
#include <QList>
#include <QMenu>
#include <QMenuBar>
#include <QPointer>
#include <QToolBar>
#include <QWidget>

#include <aide/hierarchicalid.hpp>

#include "actions/actionregistry.hpp"
#include "mocksettings.hpp"
#include "recordinglogger.hpp"

using aide::ActionRegistry;
using aide::ActionRegistryInterface;
using aide::HierarchicalId;
using aide::MenuEntryHandle;
using aide::test::MockSettings;
using aide::test::RecordingLogger;

namespace
{
    const HierarchicalId FILE_MENU{HierarchicalId("Main Menu")("File")};
    const HierarchicalId TOOLS_MENU{HierarchicalId("Main Menu")("Tools")};
    const HierarchicalId PLUGIN_MENU{HierarchicalId("plugin")("menu")};
    const HierarchicalId NESTED{HierarchicalId("plugin")("nested")};
    const HierarchicalId OPEN{HierarchicalId("file")("open")};
    const HierarchicalId QUIT{HierarchicalId("file")("quit")};
    const HierarchicalId IMPORT{HierarchicalId("plugin")("import")};
    const HierarchicalId UNKNOWN{HierarchicalId("un")("known")};

    // A File menu holding Open and Quit, and an Import action in no menu.
    class MenuFixture
    {
    public:
        MenuFixture()
        {
            registry.registerAction(&open, OPEN);
            registry.registerAction(&quit, QUIT);
            registry.registerAction(&import, IMPORT);
            file->addAction(&open);
            file->addAction(&quit);
        }

        [[nodiscard]] QMenu* menu(const HierarchicalId& id) const
        {
            const auto it = registry.menus().find(id);
            return it == registry.menus().end() ? nullptr : it->second->menu();
        }

        MockSettings settings;
        std::shared_ptr<RecordingLogger> logger{
            std::make_shared<RecordingLogger>()};
        ActionRegistry actionRegistry{settings, logger};
        ActionRegistryInterface& registry{actionRegistry};
        QWidget window;
        QAction open{"Open"};
        QAction quit{"Quit"};
        QAction import{"Import"};
        QMenu* file{registry.createMenu(FILE_MENU, &window)->menu()};
    };
} // namespace

TEST_CASE("Unregistering an action removes it from every menu and toolbar")
{
    MenuFixture fixture;
    QMenuBar menuBar;
    QToolBar toolBar;
    fixture.file->addAction(&fixture.import);
    menuBar.addAction(&fixture.import);
    toolBar.addAction(&fixture.open);
    toolBar.addAction(&fixture.import);

    fixture.registry.unregisterAction(IMPORT);

    REQUIRE(fixture.file->actions() ==
            QList<QAction*>{&fixture.open, &fixture.quit});
    REQUIRE(menuBar.actions().isEmpty());
    REQUIRE(toolBar.actions() == QList<QAction*>{&fixture.open});
}

TEST_CASE("An action can be added to an existing menu")
{
    MenuFixture fixture;

    SECTION("at the end")
    {
        const auto handle = fixture.registry.addActionToMenu(FILE_MENU, IMPORT);

        REQUIRE(handle != MenuEntryHandle{});
        REQUIRE(fixture.file->actions() ==
                QList<QAction*>{&fixture.open, &fixture.quit, &fixture.import});
    }

    SECTION("before a given action")
    {
        fixture.registry.addActionToMenu(FILE_MENU, IMPORT, QUIT);

        REQUIRE(fixture.file->actions() ==
                QList<QAction*>{&fixture.open, &fixture.import, &fixture.quit});
    }

    SECTION("at the end with a warning if the given action is not in the menu")
    {
        fixture.registry.addActionToMenu(FILE_MENU, IMPORT, UNKNOWN);

        REQUIRE(fixture.file->actions().last() == &fixture.import);
        REQUIRE(fixture.logger->hasWarningMentioning(UNKNOWN.name()));
    }
}

TEST_CASE("Adding to a menu is refused with a warning")
{
    MenuFixture fixture;
    const QList<QAction*> before = fixture.file->actions();
    MenuEntryHandle handle;

    SECTION("if there is no such menu")
    {
        handle = fixture.registry.addActionToMenu(UNKNOWN, IMPORT);
    }
    SECTION("if there is no such menu for a separator")
    {
        handle = fixture.registry.addSeparatorToMenu(UNKNOWN);
    }
    SECTION("if there is no such menu for a submenu")
    {
        handle = fixture.registry.addSubmenu(UNKNOWN, PLUGIN_MENU, "Plugin");
        REQUIRE_FALSE(fixture.registry.menus().contains(PLUGIN_MENU));
    }
    SECTION("if the action is not registered")
    {
        handle = fixture.registry.addActionToMenu(FILE_MENU, UNKNOWN);
    }
    SECTION("if the action is already in the menu")
    {
        handle = fixture.registry.addActionToMenu(FILE_MENU, QUIT, OPEN);
    }
    SECTION("if the submenu's ID is taken")
    {
        handle = fixture.registry.addSubmenu(FILE_MENU, FILE_MENU, "File");
    }

    REQUIRE(handle == MenuEntryHandle{});
    REQUIRE(fixture.logger->hasWarning());
    REQUIRE(fixture.file->actions() == before);
}

TEST_CASE("An action added to a menu can be removed again")
{
    MenuFixture fixture;
    fixture.registry.createMenu(TOOLS_MENU, &fixture.window);
    fixture.registry.addActionToMenu(TOOLS_MENU, IMPORT);
    const auto handle =
        fixture.registry.addActionToMenu(FILE_MENU, IMPORT, QUIT);

    fixture.registry.removeFromMenu(handle);

    REQUIRE(fixture.file->actions() ==
            QList<QAction*>{&fixture.open, &fixture.quit});
    REQUIRE(fixture.menu(TOOLS_MENU)->actions() ==
            QList<QAction*>{&fixture.import});
    REQUIRE(fixture.registry.actions().contains(IMPORT));
}

TEST_CASE("Removing a menu entry that is already gone does nothing")
{
    MenuFixture fixture;

    SECTION("with a default-constructed handle")
    {
        fixture.registry.removeFromMenu(MenuEntryHandle{});
    }
    SECTION("after its action was unregistered and added again")
    {
        const auto handle = fixture.registry.addActionToMenu(FILE_MENU, IMPORT);
        fixture.registry.unregisterAction(IMPORT);
        fixture.registry.registerAction(&fixture.import, IMPORT);
        fixture.registry.addActionToMenu(FILE_MENU, IMPORT);

        fixture.registry.removeFromMenu(handle);

        REQUIRE(fixture.file->actions().contains(&fixture.import));
    }
    SECTION("after its menu was destroyed")
    {
        const auto handle = fixture.registry.addSeparatorToMenu(FILE_MENU);
        delete fixture.file;

        fixture.registry.removeFromMenu(handle);

        REQUIRE(fixture.registry.addSeparatorToMenu(FILE_MENU) ==
                MenuEntryHandle{});
    }
}

TEST_CASE("A separator can be added to a menu and removed again")
{
    MenuFixture fixture;

    const auto first  = fixture.registry.addSeparatorToMenu(FILE_MENU, QUIT);
    const auto second = fixture.registry.addSeparatorToMenu(FILE_MENU);

    const auto added = fixture.file->actions();
    REQUIRE(added.size() == 4);
    REQUIRE(added.at(1)->isSeparator());
    REQUIRE(added.at(2) == &fixture.quit);
    REQUIRE(added.at(3)->isSeparator());

    fixture.registry.removeFromMenu(first);

    REQUIRE(fixture.file->actions() ==
            QList<QAction*>{&fixture.open, &fixture.quit, added.at(3)});

    fixture.registry.removeFromMenu(second);

    REQUIRE(fixture.file->actions() ==
            QList<QAction*>{&fixture.open, &fixture.quit});
}

TEST_CASE("A submenu can be added to a menu and filled")
{
    MenuFixture fixture;

    const auto handle =
        fixture.registry.addSubmenu(FILE_MENU, PLUGIN_MENU, "Plugin", QUIT);
    fixture.registry.addActionToMenu(PLUGIN_MENU, IMPORT);

    REQUIRE(handle != MenuEntryHandle{});
    auto* submenu = fixture.menu(PLUGIN_MENU);
    REQUIRE(submenu != nullptr);
    REQUIRE(submenu->title() == "Plugin");
    REQUIRE(submenu->actions() == QList<QAction*>{&fixture.import});
    REQUIRE(fixture.file->actions() == QList<QAction*>{&fixture.open,
                                                       submenu->menuAction(),
                                                       &fixture.quit});
}

TEST_CASE("Removing a submenu removes everything added to it")
{
    MenuFixture fixture;
    const auto handle =
        fixture.registry.addSubmenu(FILE_MENU, PLUGIN_MENU, "Plugin");
    fixture.registry.addActionToMenu(PLUGIN_MENU, IMPORT);
    fixture.registry.addSubmenu(PLUGIN_MENU, NESTED, "Nested");
    const auto nestedSeparator = fixture.registry.addSeparatorToMenu(NESTED);

    fixture.registry.removeFromMenu(handle);

    REQUIRE(fixture.file->actions() ==
            QList<QAction*>{&fixture.open, &fixture.quit});
    REQUIRE_FALSE(fixture.registry.menus().contains(PLUGIN_MENU));
    REQUIRE_FALSE(fixture.registry.menus().contains(NESTED));
    REQUIRE(fixture.registry.actions().contains(IMPORT));

    fixture.registry.removeFromMenu(nestedSeparator);

    REQUIRE(fixture.registry.addSubmenu(FILE_MENU, PLUGIN_MENU, "Plugin") !=
            MenuEntryHandle{});
}

TEST_CASE("A submenu can be removed by one of its own actions")
{
    MenuFixture fixture;
    const auto handle =
        fixture.registry.addSubmenu(FILE_MENU, PLUGIN_MENU, "Plugin");
    fixture.registry.addActionToMenu(PLUGIN_MENU, IMPORT);
    const QPointer<QMenu> submenu{fixture.menu(PLUGIN_MENU)};
    REQUIRE(submenu != nullptr);
    bool aliveDuringTrigger{false};
    QObject::connect(&fixture.import, &QAction::triggered, &fixture.window,
                     [&] {
                         fixture.registry.removeFromMenu(handle);
                         aliveDuringTrigger = !submenu.isNull();
                     });

    fixture.import.trigger();

    REQUIRE(aliveDuringTrigger);
    REQUIRE_FALSE(fixture.registry.menus().contains(PLUGIN_MENU));
}
