#ifndef SAMPLE_SAMPLE_PLUGIN_HPP
#define SAMPLE_SAMPLE_PLUGIN_HPP

#include <memory>
#include <vector>

#include <QCoreApplication>

#include <aide/plugininterface.hpp>
#include <aide/registration.hpp>

class QAction;

namespace demo
{
    class WorkspaceService;
} // namespace demo

namespace aide
{
    class PluginContext;
} // namespace aide

namespace sample
{
    class SampleNotes;

    /**
     * @brief The Sample plugin of the demo: one of every kind of
     * contribution a plugin can make.
     *
     * A "Sample" submenu in the demo's "Demo" menu with three actions, a
     * settings page, the "Sample Notes" Tool Window, a Notification Group,
     * a Close Check for an unsaved note, two Help Topics on its own help
     * site, the demo's demo::WorkspaceService in use and its own
     * sample::NotesService published. aIDE removes all but the Registrations
     * when it stops; those it undoes itself.
     */
    class SamplePlugin : public aide::PluginInterface
    {
        Q_DECLARE_TR_FUNCTIONS(sample::SamplePlugin)

    public:
        SamplePlugin();
        ~SamplePlugin() override;

        SamplePlugin(const SamplePlugin&)            = delete;
        SamplePlugin& operator=(const SamplePlugin&) = delete;
        SamplePlugin(SamplePlugin&&)                 = delete;
        SamplePlugin& operator=(SamplePlugin&&)      = delete;

        aide::PluginStartResult start(aide::PluginContext& context) override;

        void stop() override;

    private:
        void addActions(aide::PluginContext& context);
        void addNotesToolWindow(aide::PluginContext& context);
        void addCloseCheck(aide::PluginContext& context);

        void addProjectItem();

        demo::WorkspaceService* m_workspace{nullptr};
        std::unique_ptr<SampleNotes> m_notes;
        // aIDE removes them from the menus and the registry after stop();
        // the plugin owns them until it is destroyed.
        std::vector<std::unique_ptr<QAction>> m_actions;
        std::vector<aide::Registration> m_projectItems;
        int m_projectItemCount{0};
    };
} // namespace sample

#endif // SAMPLE_SAMPLE_PLUGIN_HPP
