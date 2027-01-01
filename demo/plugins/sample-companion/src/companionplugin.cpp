#include "companionplugin.hpp"

#include <QAction>
#include <QString>

#include <aide/plugincontext.hpp>
#include <demo/demomenu.hpp>
#include <demo/workspaceservice.hpp>
#include <sample/notesservice.hpp>

#include "companionhelptopics.hpp"
#include "companionsettingspage.hpp"

using aide::PluginContext;
using aide::PluginStartResult;
using sample_companion::CompanionPlugin;

CompanionPlugin::CompanionPlugin()  = default;
CompanionPlugin::~CompanionPlugin() = default;

PluginStartResult CompanionPlugin::start(PluginContext& context)
{
    // aIDE starts the plugin only while Sample runs, and Sample publishes
    // its NotesService in its start(); the demo publishes its workspace.
    m_notes     = context.services().find<sample::NotesService>();
    m_workspace = context.services().find<demo::WorkspaceService>();
    if (m_notes == nullptr || m_workspace == nullptr) {
        return PluginStartResult::failure(
            tr("The Sample Companion plugin needs the Sample plugin and the "
               "workspace of the demo."));
    }

    context.settingsPages().addPage(
        std::make_shared<CompanionSettingsPage>(context.versionableSettings()));
    addActions(context);
    context.declareHelpTopic(overviewHelpTopic());
    context.declareHelpTopic(settingsHelpTopic());
    return PluginStartResult::success();
}

void CompanionPlugin::stop()
{
    // Valid until stop() returns.
    m_notes     = nullptr;
    m_workspace = nullptr;
}

void CompanionPlugin::addActions(PluginContext& context)
{
    const auto menu = context.makeId("menu");
    context.menus().addSubmenu(demo::demoMenuId(), menu,
                               tr("Sample Companion"));

    auto add = [this, &context, &menu](const char* name, const QString& text,
                                       auto onTriggered) {
        const auto& action =
            m_actions.emplace_back(std::make_unique<QAction>(text));
        QObject::connect(action.get(), &QAction::triggered, action.get(),
                         onTriggered);
        const auto id = context.makeId(name);
        context.actions().registerAction(action.get(), id);
        context.menus().addActionToMenu(menu, id);
    };

    // The context stays valid while the actions can be triggered: aIDE
    // removes them after stop(), which forgets the Services.
    add("add-line", tr("Add Line to Sample Note"), [this, &context] {
        if (m_notes == nullptr) { return; }
        m_notes->appendLine(
            CompanionSettingsPage::line(context.versionableSettings()));
    });
    add("show-note", tr("Show Sample Note in Log"), [this] {
        if (m_notes == nullptr || m_workspace == nullptr) { return; }
        m_workspace->showMessage(m_notes->note());
    });
}
