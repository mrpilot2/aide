#include "managedplugincontext.hpp"

#include <set>
#include <utility>

#include <QWidget>

#include <aide/pluginid.hpp>

using aide::ActionContributionsInterface;
using aide::HierarchicalId;
using aide::LoggerPtr;
using aide::MenuContributionsInterface;
using aide::PluginDescriptor;
using aide::PluginId;
using aide::SettingsInterface;
using aide::ToolWindowContributionsInterface;
using aide::core::ManagedPluginContext;

namespace
{
    // The text is never freed: a Plugin may keep IDs in static variables,
    // which outlive its Plugin Context.
    const char* permanentText(const PluginId& id)
    {
        static std::set<std::string> texts;
        return texts.insert(id.value().toStdString()).first->c_str();
    }
} // namespace

ManagedPluginContext::ManagedPluginContext(PluginDescriptor descriptor,
                                           PluginContextResources resources,
                                           LoggerPtr logger)
    : m_descriptor{std::move(descriptor)}
    , m_idLevel{permanentText(m_descriptor.id())}
    , m_resources{std::move(resources)}
    , m_pluginLogger{m_resources.createLogger(m_idLevel)}
    , m_versionableSettings{m_resources.versionableSettings, m_idLevel}
    , m_unversionableSettings{m_resources.unversionableSettings, m_idLevel}
    , m_contributions{m_idLevel, m_resources.actionRegistry,
                      m_resources.toolWindowManager, std::move(logger)}
{}

void ManagedPluginContext::removeContributions()
{
    m_contributions.removeAll();
}

const PluginDescriptor& ManagedPluginContext::descriptor() const
{
    return m_descriptor;
}

HierarchicalId ManagedPluginContext::makeId(const char* level) const
{
    return HierarchicalId(m_idLevel)(level);
}

LoggerPtr ManagedPluginContext::logger() const
{
    return m_pluginLogger;
}

LoggerPtr ManagedPluginContext::logger(const std::string& name) const
{
    return m_resources.createLogger(std::string{m_idLevel} + "." + name);
}

SettingsInterface& ManagedPluginContext::versionableSettings()
{
    return m_versionableSettings;
}

SettingsInterface& ManagedPluginContext::unversionableSettings()
{
    return m_unversionableSettings;
}

QWidget* ManagedPluginContext::dialogParent() const
{
    return m_resources.dialogParent;
}

ActionContributionsInterface& ManagedPluginContext::actions()
{
    return m_contributions;
}

MenuContributionsInterface& ManagedPluginContext::menus()
{
    return m_contributions;
}

ToolWindowContributionsInterface& ManagedPluginContext::toolWindows()
{
    return m_contributions;
}
