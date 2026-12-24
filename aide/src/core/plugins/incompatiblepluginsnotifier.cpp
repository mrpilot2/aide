#include "incompatiblepluginsnotifier.hpp"

#include <QCoreApplication>
#include <QStringList>

#include <aide/notificationmanagerinterface.hpp>
#include <aide/settingsinterface.hpp>

#include "pluginmanager.hpp"
#include "settings/commonsettingskeys.hpp"

using aide::HierarchicalId;
using aide::NotificationManagerInterface;
using aide::SettingsInterface;
using aide::core::IncompatiblePluginsNotifier;
using aide::core::settings::KEYS;

namespace
{
    HierarchicalId groupId()
    {
        return HierarchicalId("aide")("plugins");
    }
} // namespace

IncompatiblePluginsNotifier::IncompatiblePluginsNotifier(
    NotificationManagerInterface& notifications, SettingsInterface& settings)
    : m_notifications{notifications}
    , m_settings{settings}
{
    m_notifications.registerGroup(
        {.id          = groupId(),
         .displayName = QCoreApplication::translate(
             "aide::core::IncompatiblePluginsNotifier", "Plugins"),
         .defaultDisplayType = aide::NotificationDisplayType::StickyBalloon,
         .logByDefault       = true});
}

void IncompatiblePluginsNotifier::notify(
    const std::vector<PluginRecord>& plugins) const
{
    QStringList ids;
    QStringList lines;
    for (const auto& plugin : plugins) {
        if (plugin.state != PluginState::Incompatible) { continue; }
        ids.append(plugin.descriptor.id().value());
        lines.append(QStringLiteral("%1: %2").arg(plugin.descriptor.name(),
                                                  plugin.reason));
    }
    ids.sort();

    const auto& key = KEYS().PLUGINS.NOTIFIED_INCOMPATIBLE_PLUGINS;
    if (ids == m_settings.value(key).toStringList()) { return; }
    m_settings.setValue(key, ids);
    if (ids.isEmpty()) { return; }

    m_notifications.post(
        {.groupId = groupId(),
         .type    = aide::NotificationType::Warning,
         .title   = QCoreApplication::translate(
             "aide::core::IncompatiblePluginsNotifier", "Incompatible plugins"),
         .content   = lines.join(QLatin1Char{'\n'}),
         .actions   = {},
         .id        = {},
         .timestamp = {}});
}
