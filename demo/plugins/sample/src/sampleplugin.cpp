#include "sampleplugin.hpp"

#include <QAction>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QString>

#include <aide/hierarchicalid.hpp>
#include <aide/notification.hpp>
#include <aide/notificationdisplaytype.hpp>
#include <aide/notificationgroup.hpp>
#include <aide/plugincontext.hpp>
#include <aide/toolwindowdescriptor.hpp>
#include <demo/demomenu.hpp>
#include <demo/workspaceservice.hpp>
#include <sample/notesservice.hpp>

#include "samplehelptopics.hpp"
#include "samplenotes.hpp"
#include "samplesettingspage.hpp"

using aide::CloseCheckAnswer;
using aide::PluginContext;
using aide::PluginStartResult;
using sample::notesHelpTopic;
using sample::SamplePlugin;
using sample::settingsHelpTopic;

namespace
{
    // The group of the plugin's notifications.
    aide::HierarchicalId notificationGroupId(const PluginContext& context)
    {
        return context.makeId("notifications");
    }

    void declareHelpTopics(PluginContext& context)
    {
        context.declareHelpTopic(notesHelpTopic());
        context.declareHelpTopic(settingsHelpTopic());
    }

    void postNotification(PluginContext& context)
    {
        aide::Notification notification{};
        notification.groupId = notificationGroupId(context);
        notification.title   = SamplePlugin::tr("Sample");
        notification.content =
            SamplePlugin::tr("The Sample plugin posted this notification.");
        context.notifications().post(notification);
    }
} // namespace

SamplePlugin::SamplePlugin()  = default;
SamplePlugin::~SamplePlugin() = default;

PluginStartResult SamplePlugin::start(PluginContext& context)
{
    // The demo's Service; without it there is no workspace to work with.
    m_workspace = context.services().find<demo::WorkspaceService>();
    if (m_workspace == nullptr) {
        return PluginStartResult::failure(
            tr("The Sample plugin needs the workspace of the demo."));
    }

    m_notes = std::make_unique<SampleNotes>(context.unversionableSettings());
    context.services().publish<NotesService>(*m_notes);

    context.notifications().registerGroup(
        {.id                 = notificationGroupId(context),
         .displayName        = tr("Sample"),
         .defaultDisplayType = aide::NotificationDisplayType::Balloon,
         .logByDefault       = true});
    context.settingsPages().addPage(
        std::make_shared<SampleSettingsPage>(context.versionableSettings()));

    addActions(context);
    addNotesToolWindow(context);
    addCloseCheck(context);
    declareHelpTopics(context);
    return PluginStartResult::success();
}

void SamplePlugin::stop()
{
    // Turning the plugin off keeps the note, like quitting after the Close
    // Check's "Save".
    if (m_notes->isModified()) { m_notes->save(); }
    // The workspace is valid until stop() returns, so undo them now.
    m_projectItems.clear();
    m_workspace = nullptr;
}

void SamplePlugin::addActions(PluginContext& context)
{
    const auto menu = context.makeId("menu");
    context.menus().addSubmenu(demo::demoMenuId(), menu, tr("Sample"));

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
    // removes them after stop(), which forgets the workspace.
    add("say-hello", tr("Say Hello"), [this, &context] {
        if (m_workspace == nullptr) { return; }
        m_workspace->showMessage(
            SampleSettingsPage::greeting(context.versionableSettings()));
    });
    add("add-project-item", tr("Add Project Item"),
        [this] { addProjectItem(); });
    add("post-notification", tr("Post Notification"),
        [&context] { postNotification(context); });
}

void SamplePlugin::addNotesToolWindow(PluginContext& context)
{
    // NOLINTNEXTLINE(cppcoreguidelines-owning-memory): the Tool Window's.
    auto* editor = new QPlainTextEdit;
    editor->setPlaceholderText(tr("Write a note; Save Note keeps it."));
    editor->setPlainText(m_notes->note());
    QObject::connect(editor, &QPlainTextEdit::textChanged, m_notes.get(),
                     [notes = m_notes.get(), editor] {
                         notes->setNote(editor->toPlainText());
                     });
    QObject::connect(m_notes.get(), &SampleNotes::noteChanged, editor,
                     [editor](const QString& note) {
                         if (editor->toPlainText() != note) {
                             editor->setPlainText(note);
                         }
                     });

    const auto id = context.makeId("notes");
    constexpr int notesWidth{240};
    // Refused, and the editor deleted, when the demo runs without Tool
    // Windows; the note is still there for the NotesService.
    if (!context.toolWindows().registerToolWindow(
            aide::ToolWindowDescriptor{id, tr("Sample Notes")}
                .setDefaultPlace(aide::ToolWindowAnchor::Right,
                                 aide::ToolWindowSplit::Secondary)
                .setInitiallyVisible(false)
                .setInitialSize(notesWidth)
                .setHelpTopic(notesHelpTopic()),
            editor)) {
        return;
    }

    // NOLINTNEXTLINE(cppcoreguidelines-owning-memory): the Tool Window's.
    auto* save = new QAction{tr("Save Note")};
    QObject::connect(save, &QAction::triggered, m_notes.get(),
                     [notes = m_notes.get()] { notes->save(); });
    context.toolWindows().addTitleAction(id, save);
}

void SamplePlugin::addCloseCheck(PluginContext& context)
{
    // Asks only while the note has unsaved changes. Saving is allowed,
    // discarding is left to the end: a later check may keep the
    // application open.
    context.closeChecks().registerCloseCheck([this, &context] {
        if (!m_notes->isModified()) { return CloseCheckAnswer::GoOn; }
        const auto answer = QMessageBox::question(
            context.dialogParent(), tr("Sample"),
            tr("The Sample note has unsaved changes. Save them before "
               "closing?"),
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
            QMessageBox::Save);
        if (answer == QMessageBox::Cancel) {
            return CloseCheckAnswer::StayOpen;
        }
        if (answer == QMessageBox::Save) { m_notes->save(); }
        return CloseCheckAnswer::GoOn;
    });
}

void SamplePlugin::addProjectItem()
{
    if (m_workspace == nullptr) { return; }
    ++m_projectItemCount;
    m_projectItems.push_back(m_workspace->registerProjectItem(
        QStringLiteral("sample-%1.txt").arg(m_projectItemCount)));
}
