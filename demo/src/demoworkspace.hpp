#ifndef DEMO_DEMO_WORKSPACE_HPP
#define DEMO_DEMO_WORKSPACE_HPP

#include <QStandardItemModel>
#include <QString>

#include <aide/hierarchicalid.hpp>
#include <aide/registration.hpp>
#include <demo/workspaceservice.hpp>

namespace aide
{
    class NotificationContributionsInterface;
} // namespace aide

namespace demo
{
    /**
     * @brief The demo's workspace: the project shown in the Project Tool
     * Window, and the demo::WorkspaceService the demo publishes for its
     * Plugins.
     *
     * Must outlive the Plugins: destroy it after the Application.
     */
    class DemoWorkspace : public WorkspaceService
    {
    public:
        /// Registers the Notification Group of the workspace's messages
        /// with @p notifications, which must outlive the workspace's use.
        explicit DemoWorkspace(
            aide::NotificationContributionsInterface& notifications);

        /// The Notification Group of showMessage(), logged and shown nowhere
        /// else by default.
        [[nodiscard]] static const aide::HierarchicalId& messageGroupId();

        void showMessage(const QString& text) override;

        aide::Registration registerProjectItem(const QString& name) override;

        /// The project's files, a made-up tree with the project as its only
        /// root; the Project Tool Window shows it.
        [[nodiscard]] QStandardItemModel& projectModel();
        [[nodiscard]] const QStandardItemModel& projectModel() const;

    private:
        aide::NotificationContributionsInterface& m_notifications;
        QStandardItemModel m_projectModel;
    };
} // namespace demo

#endif // DEMO_DEMO_WORKSPACE_HPP
