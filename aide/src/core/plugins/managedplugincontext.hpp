#ifndef AIDE_MANAGED_PLUGIN_CONTEXT_HPP
#define AIDE_MANAGED_PLUGIN_CONTEXT_HPP

#include <functional>
#include <string>

#include <QPointer>
#include <QWidget>

#include <aide/hierarchicalid.hpp>
#include <aide/loggerinterface.hpp>
#include <aide/plugincontext.hpp>
#include <aide/plugindescriptor.hpp>

#include "plugincontributions.hpp"
#include "pluginsettings.hpp"

namespace aide
{
    class ActionRegistryInterface;
    class SettingsInterface;
    class ToolWindowManagerInterface;
} // namespace aide

namespace aide::core
{
    /// What Plugins get access to, limited by their Plugin Contexts. The
    /// referenced objects must outlive the contexts.
    struct PluginContextResources
    {
        ActionRegistryInterface& actionRegistry;
        ToolWindowManagerInterface& toolWindowManager;
        SettingsInterface& versionableSettings;
        SettingsInterface& unversionableSettings;
        QPointer<QWidget> dialogParent;
        /// Returns the logger with the given name, the same one for the same
        /// name. Called on any thread.
        std::function<LoggerPtr(const std::string&)> createLogger;
    };

    /// The Plugin Context of one start of a Plugin.
    class ManagedPluginContext : public PluginContext
    {
    public:
        /// @param logger for what aIDE has to say about the Plugin.
        ManagedPluginContext(PluginDescriptor descriptor,
                             PluginContextResources resources,
                             LoggerPtr logger);

        /// Removes everything the Plugin added and accepts nothing more. Call
        /// it before destroying the Plugin object.
        void removeContributions();

        [[nodiscard]] const PluginDescriptor& descriptor() const override;

        [[nodiscard]] HierarchicalId makeId(const char* level) const override;

        [[nodiscard]] LoggerPtr logger() const override;

        [[nodiscard]] LoggerPtr logger(const std::string& name) const override;

        [[nodiscard]] SettingsInterface& versionableSettings() override;

        [[nodiscard]] SettingsInterface& unversionableSettings() override;

        [[nodiscard]] QWidget* dialogParent() const override;

        [[nodiscard]] ActionContributionsInterface& actions() override;

        [[nodiscard]] MenuContributionsInterface& menus() override;

        [[nodiscard]] ToolWindowContributionsInterface& toolWindows() override;

    private:
        PluginDescriptor m_descriptor;
        // The Plugin ID as a level of HierarchicalIds, which don't copy it.
        const char* m_idLevel;
        PluginContextResources m_resources;
        LoggerPtr m_pluginLogger;
        PluginSettings m_versionableSettings;
        PluginSettings m_unversionableSettings;
        PluginContributions m_contributions;
    };
} // namespace aide::core

#endif // AIDE_MANAGED_PLUGIN_CONTEXT_HPP
