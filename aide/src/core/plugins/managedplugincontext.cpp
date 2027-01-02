#include "managedplugincontext.hpp"

#include <cstdint>
#include <set>
#include <utility>

#include <QWidget>

#include <aide/pluginid.hpp>

using aide::ActionContributionsInterface;
using aide::AppearanceContributionsInterface;
using aide::BannerContributionsInterface;
using aide::CloseCheckRegistryInterface;
using aide::HelpTopicId;
using aide::HierarchicalId;
using aide::LoggerPtr;
using aide::MenuContributionsInterface;
using aide::NotificationContributionsInterface;
using aide::PluginDescriptor;
using aide::PluginId;
using aide::ServicesInterface;
using aide::SettingsInterface;
using aide::SettingsPageContributionsInterface;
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
                                           std::uint64_t closeCheckPrecedence,
                                           DependencyIds dependencies,
                                           LoggerPtr logger,
                                           bool setsCentralWidget)
    : m_descriptor{std::move(descriptor)}
    , m_idLevel{permanentText(m_descriptor.id())}
    , m_resources{std::move(resources)}
    , m_pluginLogger{m_resources.createLogger(m_idLevel)}
    , m_versionableSettings{m_resources.versionableSettings, m_idLevel}
    , m_unversionableSettings{m_resources.unversionableSettings, m_idLevel}
    , m_gate{m_idLevel, std::move(logger)}
    , m_contributions{m_gate, m_resources.actionRegistry,
                      m_resources.toolWindowManager}
    , m_settingsPages{m_gate, m_resources.settingsPageRegistry}
    , m_notifications{m_gate, m_resources.notificationManager}
    , m_banners{m_gate, m_resources.createBanners ? m_resources.createBanners()
                                                  : nullptr}
    , m_centralWidget{m_gate, m_resources.mainWindow, setsCentralWidget}
    , m_appearance{m_gate, m_resources.appearanceManager}
    , m_closeChecks{m_gate, m_resources.closeCheckRegistry,
                    closeCheckPrecedence}
    , m_helpTopics{m_gate, m_resources.help, m_descriptor}
    , m_services{m_gate, m_resources.serviceRegistry, std::move(dependencies)}
{}

void ManagedPluginContext::removeContributions()
{
    // First, so that plugin code that runs meanwhile, such as the destructor of
    // a Tool Window's content, changes nothing.
    m_gate.close();
    m_closeChecks.removeAll();
    m_banners.removeAll();
    m_centralWidget.remove();
    m_notifications.removeAll();
    m_contributions.removeAll();
    m_settingsPages.removeAll();
    m_appearance.removeAll();
    m_helpTopics.removeAll();
    // Last: what runs while the rest is removed may still use them.
    m_services.removeAll();
}

void ManagedPluginContext::endStart()
{
    m_services.endStart();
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

SettingsPageContributionsInterface& ManagedPluginContext::settingsPages()
{
    return m_settingsPages;
}

NotificationContributionsInterface& ManagedPluginContext::notifications()
{
    return m_notifications;
}

BannerContributionsInterface& ManagedPluginContext::banners()
{
    return m_banners;
}

AppearanceContributionsInterface& ManagedPluginContext::appearance()
{
    return m_appearance;
}

CloseCheckRegistryInterface& ManagedPluginContext::closeChecks()
{
    return m_closeChecks;
}

ServicesInterface& ManagedPluginContext::services()
{
    return m_services;
}

bool ManagedPluginContext::declareHelpTopic(const HelpTopicId& id)
{
    return m_helpTopics.declareHelpTopic(id);
}

bool ManagedPluginContext::setCentralWidget(QWidget* widget)
{
    return m_centralWidget.set(widget);
}
