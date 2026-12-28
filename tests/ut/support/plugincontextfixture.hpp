#ifndef AIDE_PLUGIN_CONTEXT_FIXTURE_HPP
#define AIDE_PLUGIN_CONTEXT_FIXTURE_HPP

#include <functional>
#include <memory>
#include <utility>

#include <catch2/catch_test_macros.hpp>

#include <QAction>
#include <QKeySequence>
#include <QMenu>
#include <QPointer>
#include <QStringList>
#include <QWidget>

#include <aide/hierarchicalid.hpp>
#include <aide/plugincontext.hpp>
#include <aide/toolwindowdescriptor.hpp>

#include "inmemorypluginloader.hpp"
#include "pluginmanagerfixture.hpp"
#include "plugins/pluginmanager.hpp"

namespace aide::test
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
        std::unique_ptr<core::PluginManager> manager;
        // Valid while the plugin runs.
        PluginContext* context{nullptr};
    };
} // namespace aide::test

#endif // AIDE_PLUGIN_CONTEXT_FIXTURE_HPP
