#include "contributingplugin.hpp"

#include <QObject>
#include <QWidget>

#include <aide/aideconstants.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/plugincontext.hpp>

#include "pluginevents.hpp"

using aide::HierarchicalId;
using aide::PluginStartResult;
using aide::ToolWindowDescriptor;
using aide::constants::CONSTANTS;
using aide::test::ContributingPlugin;

ContributingPlugin::~ContributingPlugin()
{
    recordPluginEvent("destroy plugin");
}

PluginStartResult ContributingPlugin::start(PluginContext& context)
{
    const auto tools = context.makeId("tools");
    const auto open  = context.makeId("open");

    context.actions().registerAction(&m_open, open, "Opens something");
    context.menus().addSubmenu(CONSTANTS().MENU_FILE, tools, "Tools",
                               CONSTANTS().FILE_QUIT);
    context.menus().addActionToMenu(tools, open);

    auto* content = new QWidget;
    QObject::connect(content, &QObject::destroyed,
                     [] { recordPluginEvent("destroy content"); });
    if (context.toolWindows().registerToolWindow(
            ToolWindowDescriptor{tools, "Tools"}, content)) {
        context.toolWindows().show(tools);
    }

    const HierarchicalId key{"greeting"};
    context.versionableSettings().setValue(key, "Hello");
    context.unversionableSettings().setValue(key, "Hi");
    context.logger()->info("A greeting from the plugin");
    context.logger("part")->info("A greeting from its part");
    recordPluginEvent(QByteArray{"dialog parent "} +
                      context.dialogParent()->metaObject()->className());
    return PluginStartResult::success();
}

void ContributingPlugin::stop()
{
    recordPluginEvent("stop");
}
