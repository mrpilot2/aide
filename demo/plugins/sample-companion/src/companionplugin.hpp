#ifndef SAMPLE_COMPANION_COMPANION_PLUGIN_HPP
#define SAMPLE_COMPANION_COMPANION_PLUGIN_HPP

#include <memory>
#include <vector>

#include <QCoreApplication>

#include <aide/plugininterface.hpp>

class QAction;

namespace demo
{
    class WorkspaceService;
} // namespace demo

namespace sample
{
    class NotesService;
} // namespace sample

namespace aide
{
    class PluginContext;
} // namespace aide

namespace sample_companion
{
    /**
     * @brief The Sample Companion plugin of the demo: a plugin that depends
     * on another one.
     *
     * Its plugin.json declares a Plugin Dependency on Sample, whose
     * sample::NotesService it uses, an Optional Dependency on a Plugin ID no
     * plugin has, "requiresRestart" and no "helpBaseUrl", so its Help Topics
     * open on the demo's help site. It adds a "Sample Companion" submenu to
     * the demo's "Demo" menu and a settings page for the line it adds to
     * the Sample note.
     */
    class CompanionPlugin : public aide::PluginInterface
    {
        Q_DECLARE_TR_FUNCTIONS(sample_companion::CompanionPlugin)

    public:
        CompanionPlugin();
        ~CompanionPlugin() override;

        CompanionPlugin(const CompanionPlugin&)            = delete;
        CompanionPlugin& operator=(const CompanionPlugin&) = delete;
        CompanionPlugin(CompanionPlugin&&)                 = delete;
        CompanionPlugin& operator=(CompanionPlugin&&)      = delete;

        aide::PluginStartResult start(aide::PluginContext& context) override;

        void stop() override;

    private:
        void addActions(aide::PluginContext& context);

        demo::WorkspaceService* m_workspace{nullptr};
        sample::NotesService* m_notes{nullptr};
        // aIDE removes them from the menus and the registry after stop();
        // the plugin owns them until it is destroyed.
        std::vector<std::unique_ptr<QAction>> m_actions;
    };
} // namespace sample_companion

#endif // SAMPLE_COMPANION_COMPANION_PLUGIN_HPP
