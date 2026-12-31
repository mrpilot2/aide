#ifndef DEMO_WORKSPACE_SERVICE_HPP
#define DEMO_WORKSPACE_SERVICE_HPP

#include <QString>

#include <aide/registration.hpp>
#include <aide/serviceid.hpp>

namespace demo
{
    /**
     * @brief What the demo application offers its Plugins: the Service in
     * the demo's Plugin SDK. A Plugin finds it with
     * `context.services().find<demo::WorkspaceService>()`.
     *
     * The demo publishes it before it starts the Plugins; it stays valid
     * until the Plugin's stop() returns. GUI thread only.
     */
    class WorkspaceService
    {
    public:
        static constexpr aide::ServiceId serviceId{"org.aide.demo.workspace",
                                                   1};

        virtual ~WorkspaceService() = default;

        /// Adds @p text to the notification log, as a message of the
        /// workspace.
        virtual void showMessage(const QString& text) = 0;

        /**
         * @brief Adds an entry @p name to the project in the Project Tool
         * Window, after the entries already there.
         * @return the handle that removes the entry again when it is
         *         destroyed; keep it as a member.
         */
        virtual aide::Registration registerProjectItem(const QString& name) = 0;
    };
} // namespace demo

#endif // DEMO_WORKSPACE_SERVICE_HPP
