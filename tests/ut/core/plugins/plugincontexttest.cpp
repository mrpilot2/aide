#include <functional>
#include <memory>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <QAction>
#include <QKeySequence>
#include <QMenu>
#include <QPointer>
#include <QToolBar>
#include <QVariant>
#include <QWidget>

#include <aide/hierarchicalid.hpp>
#include <aide/plugincontext.hpp>
#include <aide/toolwindowdescriptor.hpp>

#include "inmemorypluginloader.hpp"
#include "pluginmanagerfixture.hpp"
#include "plugins/pluginmanager.hpp"

using aide::HierarchicalId;
using aide::MenuEntryHandle;
using aide::PluginContext;
using aide::PluginStartResult;
using aide::PluginState;
using aide::ToolWindowAnchor;
using aide::ToolWindowDescriptor;
using aide::ToolWindowPlace;
using aide::ToolWindowSplit;
using aide::core::PluginManager;
using aide::test::InMemoryPlugin;
using aide::test::PluginManagerFixture;

namespace
{
    // The plugin com.acme.a, whose start() runs what the test gives, and a
    // client menu "File" with the action "Quit".
    struct PluginContextFixture : PluginManagerFixture
    {
        PluginContextFixture()
        {
            session.registry->createMenu(FILE);
            session.registry->registerAction(&quit, QUIT);
            session.registry->addActionToMenu(FILE, QUIT, {});
        }

        // Starts the plugin; the test goes on while it runs.
        void run(const std::function<void(PluginContext&)>& onStart = {},
                 InMemoryPlugin plugin                              = {})
        {
            plugin.onStart = [this, onStart](PluginContext& given) {
                context = &given;
                if (onStart) { onStart(given); }
                return PluginStartResult::success();
            };
            loader.addPlugin("/plugins", "com.acme.a", std::move(plugin));
            manager = createManager();
            REQUIRE(manager->startPlugins().empty());
            REQUIRE(record(*manager, "com.acme.a").state ==
                    PluginState::Running);
        }

        [[nodiscard]] QStringList fileMenu() const
        {
            QStringList texts;
            for (const auto* action :
                 session.registry->menus().at(FILE)->menu()->actions()) {
                texts.append(action->isSeparator() ? "---" : action->text());
            }
            return texts;
        }

        // Adds one of everything: the action "Open", also in the submenu
        // "Tools" of "File", a separator there and a shown Tool Window.
        void contribute(PluginContext& given)
        {
            given.actions().registerAction(&open, OPEN,
                                           {QKeySequence("Ctrl+O")});
            given.menus().addActionToMenu(FILE, OPEN);
            given.menus().addSeparatorToMenu(FILE);
            given.menus().addSubmenu(FILE, TOOLS, "Tools");
            given.menus().addActionToMenu(TOOLS, OPEN);
            content = new QWidget;
            given.toolWindows().registerToolWindow(
                ToolWindowDescriptor{TOOLS, "Tools"}, content);
            given.toolWindows().show(TOOLS);
        }

        [[nodiscard]] bool isEverythingRemoved() const
        {
            return !isActionRegistered(OPEN) &&
                   fileMenu() == QStringList{"Quit"} &&
                   !session.registry->menus().contains(TOOLS) &&
                   !session.manager.isRegistered(TOOLS) && content.isNull();
        }

        [[nodiscard]] bool isActionRegistered(const HierarchicalId& id) const
        {
            return session.registry->actions().contains(id);
        }

        const HierarchicalId FILE{HierarchicalId("Main Menu")("File")};
        const HierarchicalId QUIT{HierarchicalId("Main Menu")("File")("Quit")};
        const HierarchicalId OPEN{HierarchicalId("com.acme.a")("open")};
        const HierarchicalId TOOLS{HierarchicalId("com.acme.a")("tools")};

        QAction quit{"Quit"};
        QAction open{"Open"};
        // Of the Tool Window that contribute() adds.
        QPointer<QWidget> content;
        std::unique_ptr<PluginManager> manager;
        // Valid while the plugin runs.
        PluginContext* context{nullptr};
    };
} // namespace

TEST_CASE_METHOD(PluginContextFixture,
                 "A plugin logs to a logger named after its Plugin ID",
                 "[Plugins][PluginContext]")
{
    run();

    context->logger()->info("Hello");
    context->logger("import")->warn("Careful");

    REQUIRE(pluginLogger("com.acme.a")->hasInfoMentioning("Hello"));
    REQUIRE(pluginLogger("com.acme.a.import")->hasWarningMentioning("Careful"));
}

TEST_CASE_METHOD(
    PluginContextFixture,
    "A plugin's settings are limited to its own part of each store",
    "[Plugins][PluginContext]")
{
    const HierarchicalId color{HierarchicalId("Editor")("color")};
    const HierarchicalId stored{
        HierarchicalId("Plugins")("com.acme.a")("Editor")("color")};
    settings.setValue(color, "client");
    run();
    auto& versionable = context->versionableSettings();
    REQUIRE_FALSE(versionable.value(color).isValid());

    versionable.setValue(color, "red");
    context->unversionableSettings().setValue(color, "blue");

    REQUIRE(versionable.value(color) == "red");
    REQUIRE(settings.value(stored) == "red");
    REQUIRE(unversionableSettings.value(stored) == "blue");

    versionable.removeKey(color);

    REQUIRE(versionable.value(color, "none") == "none");
    REQUIRE_FALSE(settings.value(stored).isValid());
    REQUIRE(settings.value(color) == "client");
}

TEST_CASE_METHOD(PluginContextFixture,
                 "A plugin's dialogs get the main window as parent",
                 "[Plugins][PluginContext]")
{
    run();

    REQUIRE(context->dialogParent() == &mainWindow);
}

TEST_CASE_METHOD(PluginContextFixture,
                 "The Plugin Context builds IDs that start with the Plugin ID",
                 "[Plugins][PluginContext]")
{
    run();
    const auto id = context->makeId("tools")("open");

    // Also usable after the plugin was stopped.
    manager.reset();

    REQUIRE(id.name() == "com.acme.a/tools/open");
}

TEST_CASE_METHOD(PluginContextFixture,
                 "A plugin adds actions, menu entries and Tool Windows",
                 "[Plugins][PluginContext]")
{
    run();

    context->actions().registerAction(&open, OPEN, "Opens a model",
                                      {QKeySequence("Ctrl+O")});
    context->menus().addSubmenu(FILE, TOOLS, "Tools", QUIT);
    context->menus().addSeparatorToMenu(FILE, QUIT);
    context->menus().addActionToMenu(TOOLS, OPEN);
    context->toolWindows().registerToolWindow(
        ToolWindowDescriptor{TOOLS, "Tools"}, [] { return new QWidget; });
    context->toolWindows().show(TOOLS);

    REQUIRE(isActionRegistered(OPEN));
    REQUIRE(open.shortcut() == QKeySequence("Ctrl+O"));
    REQUIRE(fileMenu() == QStringList{"Tools", "---", "Quit"});
    REQUIRE(session.registry->menus().at(TOOLS)->menu()->actions() ==
            QList<QAction*>{&open});
    REQUIRE(session.view.isShown(TOOLS));
}

TEST_CASE_METHOD(PluginContextFixture,
                 "A plugin can remove what it added while it runs",
                 "[Plugins][PluginContext]")
{
    run();
    context->actions().registerAction(&open, OPEN);
    const auto separator = context->menus().addSeparatorToMenu(FILE);
    context->toolWindows().registerToolWindow(
        ToolWindowDescriptor{TOOLS, "Tools"}, new QWidget);

    context->actions().unregisterAction(OPEN);
    context->menus().removeFromMenu(separator);
    REQUIRE(context->toolWindows().unregisterToolWindow(TOOLS));

    REQUIRE_FALSE(isActionRegistered(OPEN));
    REQUIRE(fileMenu() == QStringList{"Quit"});
    REQUIRE_FALSE(session.manager.isRegistered(TOOLS));
}

TEST_CASE_METHOD(PluginContextFixture,
                 "What a plugin added is removed after stop(), before the "
                 "plugin is destroyed",
                 "[Plugins][PluginContext]")
{
    QToolBar toolBar;
    bool removedInStop{true};
    bool removedWhenDestroyed{false};
    InMemoryPlugin plugin;
    plugin.onStop = [&] {
        removedInStop = isEverythingRemoved();
    };
    plugin.onDestroy = [&] {
        removedWhenDestroyed = isEverythingRemoved();
    };
    run([this](PluginContext& given) { contribute(given); }, plugin);
    toolBar.addAction(&open);
    REQUIRE(fileMenu() == QStringList{"Quit", "Open", "---", "Tools"});

    manager->stopPlugins();

    REQUIRE_FALSE(removedInStop);
    REQUIRE(removedWhenDestroyed);
    REQUIRE(toolBar.actions().isEmpty());
    REQUIRE_FALSE(logger->hasWarning());
}

TEST_CASE_METHOD(PluginContextFixture,
                 "What a plugin added is removed after a failed start, before "
                 "the plugin is destroyed",
                 "[Plugins][PluginContext]")
{
    bool removedWhenDestroyed{false};
    InMemoryPlugin plugin;
    plugin.onDestroy = [&] {
        removedWhenDestroyed = isEverythingRemoved();
    };
    SECTION("that returned a failure")
    {
        plugin.onStart = [this](PluginContext& given) {
            contribute(given);
            return PluginStartResult::failure("No license");
        };
    }
    SECTION("that threw")
    {
        plugin.onStart = [this](PluginContext& given) -> PluginStartResult {
            contribute(given);
            throw std::runtime_error("No license");
        };
    }
    loader.addPlugin("/plugins", "com.acme.a", plugin);
    manager = createManager();

    static_cast<void>(manager->startPlugins());

    REQUIRE(removedWhenDestroyed);
    REQUIRE(record(*manager, "com.acme.a").state == PluginState::Failed);
    REQUIRE(record(*manager, "com.acme.a").reason == "No license");
}

TEST_CASE_METHOD(
    PluginContextFixture,
    "A Tool Window whose factory throws while the plugin starts is "
    "removed",
    "[Plugins][PluginContext]")
{
    InMemoryPlugin plugin;
    plugin.onStart = [this](PluginContext& given) {
        given.toolWindows().registerToolWindow(
            ToolWindowDescriptor{TOOLS, "Tools"}.setInitiallyVisible(true),
            []() -> QWidget* { throw std::runtime_error("No content"); });
        return PluginStartResult::success();
    };
    loader.addPlugin("/plugins", "com.acme.a", plugin);
    manager = createManager();

    static_cast<void>(manager->startPlugins());

    REQUIRE(record(*manager, "com.acme.a").reason == "No content");
    REQUIRE_FALSE(session.manager.isRegistered(TOOLS));
}

TEST_CASE_METHOD(PluginContextFixture,
                 "A Tool Window the plugin registered twice is removed",
                 "[Plugins][PluginContext]")
{
    run([this](PluginContext& given) { contribute(given); });
    REQUIRE_FALSE(context->toolWindows().registerToolWindow(
        ToolWindowDescriptor{TOOLS, "Again"}, [] { return new QWidget; }));

    manager->stopPlugins();

    REQUIRE(isEverythingRemoved());
}

TEST_CASE_METHOD(PluginContextFixture,
                 "The user's shortcut and Tool Window place are back when the "
                 "plugin runs again",
                 "[Plugins][PluginContext]")
{
    const QKeySequence shortcut{"Ctrl+Shift+O"};
    const ToolWindowPlace place{.anchor = ToolWindowAnchor::Bottom,
                                .split  = ToolWindowSplit::Secondary};
    run([this](PluginContext& given) { contribute(given); });
    session.registry->modifyShortcutsForAction(OPEN, {shortcut});
    session.manager.moveTo(TOOLS, place);

    manager->stopPlugins();
    manager = createManager();
    REQUIRE(manager->startPlugins().empty());

    REQUIRE(open.shortcut() == shortcut);
    REQUIRE(session.manager.place(TOOLS) == place);
    REQUIRE(session.manager.isVisible(TOOLS));
}

TEST_CASE_METHOD(PluginContextFixture,
                 "Actions and submenus with an ID that isn't the plugin's are "
                 "refused",
                 "[Plugins][PluginContext]")
{
    // Another plugin's ID may start with the same text.
    const auto foreign = GENERATE(HierarchicalId("Tools")("Open"),
                                  HierarchicalId("com.acme.ab")("open"),
                                  HierarchicalId("com.acme.a.b")("open"));
    run();

    context->actions().registerAction(&open, foreign);
    const auto submenu = context->menus().addSubmenu(FILE, foreign, "Tools");

    REQUIRE_FALSE(isActionRegistered(foreign));
    REQUIRE(submenu == MenuEntryHandle{});
    REQUIRE(fileMenu() == QStringList{"Quit"});
    REQUIRE(logger->hasErrorMentioning("com.acme.a: "));
    REQUIRE(logger->hasErrorMentioning(foreign.name()));
}

TEST_CASE_METHOD(PluginContextFixture,
                 "Tool Windows with an ID that isn't the plugin's are refused",
                 "[Plugins][PluginContext]")
{
    const HierarchicalId foreign{HierarchicalId("com.acme.ab")("tools")};
    const ToolWindowDescriptor descriptor{foreign, "Tools"};
    const QPointer<QWidget> foreignContent{new QWidget};
    run();
    auto& toolWindows = context->toolWindows();

    REQUIRE_FALSE(toolWindows.registerToolWindow(descriptor, foreignContent));
    REQUIRE_FALSE(
        toolWindows.registerToolWindow(descriptor, [] { return new QWidget; }));

    REQUIRE_FALSE(session.manager.isRegistered(foreign));
    REQUIRE(foreignContent.isNull());
    REQUIRE(logger->hasErrorMentioning(foreign.name()));
}

TEST_CASE_METHOD(PluginContextFixture,
                 "A plugin can't remove the client's actions and menu entries",
                 "[Plugins][PluginContext]")
{
    const auto separator = session.registry->addSeparatorToMenu(FILE, {});
    run();

    context->actions().unregisterAction(QUIT);
    context->menus().removeFromMenu(separator);

    REQUIRE(isActionRegistered(QUIT));
    REQUIRE(fileMenu() == QStringList{"Quit", "---"});
    REQUIRE(logger->hasErrorMentioning(QUIT.name()));
}

TEST_CASE_METHOD(PluginContextFixture,
                 "A plugin can't change the client's Tool Windows",
                 "[Plugins][PluginContext]")
{
    const HierarchicalId project{HierarchicalId("Project")};
    session.manager.registerToolWindow(ToolWindowDescriptor{project, "Project"},
                                       new QWidget);
    const QPointer<QAction> titleAction{new QAction};
    run();
    auto& toolWindows = context->toolWindows();

    toolWindows.show(project);
    REQUIRE_FALSE(toolWindows.unregisterToolWindow(project));
    REQUIRE_FALSE(toolWindows.addTitleAction(project, titleAction));
    REQUIRE(toolWindows.optionsMenu(project) == nullptr);

    REQUIRE(toolWindows.isRegistered(project));
    REQUIRE_FALSE(toolWindows.isVisible(project));
    REQUIRE(titleAction.isNull());
    REQUIRE(logger->hasErrorMentioning("Project"));
}

TEST_CASE_METHOD(PluginContextFixture,
                 "A plugin can add something until stop() returns",
                 "[Plugins][PluginContext]")
{
    bool addedInStop{false};
    bool addedLater{true};
    InMemoryPlugin plugin;
    plugin.onStop = [&] {
        context->actions().registerAction(&open, OPEN);
        addedInStop = isActionRegistered(OPEN);
    };
    plugin.onDestroy = [&] {
        context->actions().registerAction(&open, OPEN);
        context->menus().addSeparatorToMenu(FILE);
        context->toolWindows().registerToolWindow(
            ToolWindowDescriptor{TOOLS, "Tools"}, new QWidget);
        addedLater = !isEverythingRemoved();
    };
    run({}, plugin);

    manager->stopPlugins();

    REQUIRE(addedInStop);
    REQUIRE_FALSE(addedLater);
    REQUIRE_FALSE(isActionRegistered(OPEN));
    REQUIRE(logger->hasErrorMentioning("com.acme.a"));
}

TEST_CASE_METHOD(PluginContextFixture,
                 "A plugin can add something on the GUI thread only",
                 "[Plugins][PluginContext]")
{
    run([this](PluginContext& given) {
        std::thread{[&] {
            given.actions().registerAction(&open, OPEN);
            given.menus().addSeparatorToMenu(FILE);
        }}.join();
    });

    REQUIRE_FALSE(isActionRegistered(OPEN));
    REQUIRE(fileMenu() == QStringList{"Quit"});
    REQUIRE(logger->hasErrorMentioning("GUI thread"));
}
