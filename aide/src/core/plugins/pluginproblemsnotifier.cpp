#include "pluginproblemsnotifier.hpp"

#include <QCoreApplication>
#include <QStringList>

#include <aide/notificationmanagerinterface.hpp>
#include <aide/pluginrecord.hpp>
#include <aide/settingsinterface.hpp>

#include "settings/commonsettingskeys.hpp"

using aide::HierarchicalId;
using aide::NotificationManagerInterface;
using aide::NotificationType;
using aide::PluginRecord;
using aide::PluginState;
using aide::SettingsInterface;
using aide::core::PluginProblemsNotifier;
using aide::core::settings::KEYS;

namespace
{
    HierarchicalId groupId()
    {
        return HierarchicalId("aide")("plugins");
    }

    // One line for each plugin in the given state.
    QStringList reasons(const std::vector<PluginRecord>& plugins,
                        PluginState state)
    {
        QStringList lines;
        for (const auto& plugin : plugins) {
            if (plugin.state == state) {
                lines.append(QStringLiteral("%1: %2").arg(plugin.displayName(),
                                                          plugin.reason));
            }
        }
        return lines;
    }
} // namespace

PluginProblemsNotifier::PluginProblemsNotifier(
    NotificationManagerInterface& notifications, SettingsInterface& settings)
    : m_notifications{notifications}
    , m_settings{settings}
{
    m_notifications.registerGroup(
        {.id          = groupId(),
         .displayName = QCoreApplication::translate(
             "aide::core::PluginProblemsNotifier", "Plugins"),
         .defaultDisplayType = aide::NotificationDisplayType::StickyBalloon,
         .logByDefault       = true});
}

void PluginProblemsNotifier::notify(
    const std::vector<PluginRecord>& plugins) const
{
    notifyIncompatible(plugins);
    notifyFailed(plugins);
}

void PluginProblemsNotifier::notifyIncompatible(
    const std::vector<PluginRecord>& plugins) const
{
    QStringList ids;
    for (const auto& plugin : plugins) {
        if (plugin.state == PluginState::Incompatible) {
            ids.append(plugin.descriptor.id().value());
        }
    }
    ids.sort();

    const auto& key = KEYS().PLUGINS.NOTIFIED_INCOMPATIBLE_PLUGINS;
    if (ids == m_settings.value(key).toStringList()) { return; }
    m_settings.setValue(key, ids);

    post(NotificationType::Warning,
         QCoreApplication::translate("aide::core::PluginProblemsNotifier",
                                     "Incompatible plugins"),
         reasons(plugins, PluginState::Incompatible));
}

void PluginProblemsNotifier::notifyFailed(
    const std::vector<PluginRecord>& plugins) const
{
    post(NotificationType::Error,
         QCoreApplication::translate("aide::core::PluginProblemsNotifier",
                                     "Plugins that failed to start"),
         reasons(plugins, PluginState::Failed));
}

void PluginProblemsNotifier::post(NotificationType type, const QString& title,
                                  const QStringList& lines) const
{
    if (lines.isEmpty()) { return; }
    m_notifications.post({.groupId   = groupId(),
                          .type      = type,
                          .title     = title,
                          .content   = lines.join(QLatin1Char{'\n'}),
                          .actions   = {},
                          .id        = {},
                          .timestamp = {}});
}
