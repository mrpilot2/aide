#include "demoworkspace.hpp"

#include <QApplication>
#include <QPersistentModelIndex>
#include <QStandardItem>

#include <aide/notification.hpp>
#include <aide/notificationcontributionsinterface.hpp>
#include <aide/notificationdisplaytype.hpp>
#include <aide/notificationgroup.hpp>

using aide::HierarchicalId;
using aide::Registration;
using demo::DemoWorkspace;

namespace
{
    // A static, fake file tree: the demo only shows where a project view
    // would live, it doesn't read the disk.
    void fillProject(QStandardItemModel& model)
    {
        // NOLINTBEGIN(cppcoreguidelines-owning-memory): the model owns them.
        auto* root = new QStandardItem(QStringLiteral("demo-project"));
        model.appendRow(root);

        auto* src = new QStandardItem(QStringLiteral("src"));
        src->appendRow(new QStandardItem(QStringLiteral("main.cpp")));
        src->appendRow(new QStandardItem(QStringLiteral("demosetup.cpp")));
        src->appendRow(new QStandardItem(QStringLiteral("demosetup.hpp")));
        root->appendRow(src);

        auto* help = new QStandardItem(QStringLiteral("help"));
        help->appendRow(new QStandardItem(QStringLiteral("index.md")));
        root->appendRow(help);

        root->appendRow(new QStandardItem(QStringLiteral("CMakeLists.txt")));
        root->appendRow(new QStandardItem(QStringLiteral("README.md")));
        // NOLINTEND(cppcoreguidelines-owning-memory)
    }
} // namespace

DemoWorkspace::DemoWorkspace(
    aide::NotificationContributionsInterface& notifications)
    : m_notifications{notifications}
{
    fillProject(m_projectModel);
    m_notifications.registerGroup(
        {.id                 = messageGroupId(),
         .displayName        = QApplication::tr("Workspace Messages"),
         .defaultDisplayType = aide::NotificationDisplayType::None,
         .logByDefault       = true});
}

const HierarchicalId& DemoWorkspace::messageGroupId()
{
    static const HierarchicalId id{HierarchicalId("Demo")("Workspace")};
    return id;
}

void DemoWorkspace::showMessage(const QString& text)
{
    aide::Notification message{};
    message.groupId = messageGroupId();
    message.title   = QApplication::tr("Workspace");
    message.content = text;
    m_notifications.post(message);
}

Registration DemoWorkspace::registerProjectItem(const QString& name)
{
    auto* project = m_projectModel.item(0);
    // NOLINTNEXTLINE(cppcoreguidelines-owning-memory): the model owns it.
    auto* item = new QStandardItem(name);
    project->appendRow(item);

    // Follows the row when entries before it are removed.
    return Registration{[this, index = QPersistentModelIndex{item->index()}] {
        if (index.isValid()) {
            m_projectModel.removeRow(index.row(), index.parent());
        }
    }};
}

QStandardItemModel& DemoWorkspace::projectModel()
{
    return m_projectModel;
}

const QStandardItemModel& DemoWorkspace::projectModel() const
{
    return m_projectModel;
}
