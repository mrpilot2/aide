#include "pluginstatus.hpp"

#include <algorithm>

#include <QCoreApplication>

using aide::PluginId;
using aide::PluginRecord;
using aide::PluginState;
using aide::core::PluginStatusTone;

namespace
{
    bool isMissing(const PluginRecord& record)
    {
        return record.libraryPath.isEmpty();
    }

    // Not running only because the user or the client disabled it.
    bool isDisabled(const PluginRecord& record)
    {
        return record.state == PluginState::NotRunning &&
               record.reason.isEmpty() && !record.enabled;
    }
} // namespace

bool aide::core::needsAttention(const PluginRecord& record)
{
    // An enabled Plugin that isn't running without a reason hasn't been
    // started yet, or was stopped.
    if (record.state == PluginState::NotRunning) {
        return !record.reason.isEmpty();
    }
    return record.state != PluginState::Running;
}

QString aide::core::pluginStateText(const PluginRecord& record)
{
    if (isMissing(record)) { return pluginNotInstalledText(); }
    switch (record.state) {
    case PluginState::Running:
        return QCoreApplication::translate("aide::core::PluginStatus",
                                           "Running");
    case PluginState::NotRunning:
        return isDisabled(record)
                   ? QCoreApplication::translate("aide::core::PluginStatus",
                                                 "Disabled")
                   : QCoreApplication::translate("aide::core::PluginStatus",
                                                 "Not running");
    case PluginState::Failed:
        return QCoreApplication::translate("aide::core::PluginStatus",
                                           "Failed");
    case PluginState::Invalid:
        return QCoreApplication::translate("aide::core::PluginStatus",
                                           "Invalid");
    case PluginState::Incompatible:
        return QCoreApplication::translate("aide::core::PluginStatus",
                                           "Incompatible");
    }
    return {};
}

QString aide::core::pluginStatusText(const PluginRecord& record)
{
    // A missing Plugin's reason says that it isn't installed.
    auto state = isMissing(record) && record.state == PluginState::NotRunning
                     ? QCoreApplication::translate("aide::core::PluginStatus",
                                                   "Not running")
                     : pluginStateText(record);
    if (record.reason.isEmpty()) { return state; }
    return QCoreApplication::translate("aide::core::PluginStatus", "%1 — %2")
        .arg(state, record.reason);
}

PluginStatusTone aide::core::pluginStatusTone(const PluginRecord& record)
{
    switch (record.state) {
    case PluginState::Running:
        return PluginStatusTone::Success;
    case PluginState::Failed:
        return PluginStatusTone::Error;
    case PluginState::NotRunning:
        return record.reason.isEmpty() ? PluginStatusTone::Neutral
                                       : PluginStatusTone::Warning;
    case PluginState::Invalid:
    case PluginState::Incompatible:
        return PluginStatusTone::Warning;
    }
    return PluginStatusTone::Neutral;
}

QStringList aide::core::pluginTags(const PluginRecord& record,
                                   const std::vector<PluginRecord>& all)
{
    QStringList tags;
    if (record.required && record.requiredBy.empty()) {
        tags << QCoreApplication::translate("aide::core::PluginStatus",
                                            "Required by the application");
    } else if (record.required) {
        QStringList names;
        for (const auto& id : record.requiredBy) {
            names << pluginName(id, all);
        }
        tags << QCoreApplication::translate("aide::core::PluginStatus",
                                            "Required by %1")
                    .arg(names.join(QStringLiteral(", ")));
    }
    if (record.restartRequired) {
        tags << QCoreApplication::translate("aide::core::PluginStatus",
                                            "restart required");
    }
    return tags;
}

QString aide::core::pluginChangedTag()
{
    return QCoreApplication::translate("aide::core::PluginStatus",
                                       "changed, not applied");
}

QString aide::core::pluginName(const PluginId& id,
                               const std::vector<PluginRecord>& all)
{
    const auto it = std::ranges::find_if(all, [&id](const auto& record) {
        return record.descriptor.id() == id;
    });
    return it == all.end() ? id.value() : it->displayName();
}

QString aide::core::pluginNotInstalledText()
{
    return QCoreApplication::translate("aide::core::PluginStatus",
                                       "Not installed");
}
