#ifndef AIDE_PLUGIN_DETAILS_HPP
#define AIDE_PLUGIN_DETAILS_HPP

#include <vector>

#include <QString>
#include <QStringList>
#include <QUrl>
#include <QVersionNumber>

#include <aide/pluginrecord.hpp>

#include "settings/plugins/pluginstatus.hpp"

namespace aide::core
{
    /// A Plugin that another one depends on, and what has become of it.
    struct PluginDependencyDetails
    {
        QString name;
        /// Null if any version will do.
        QVersionNumber minimumVersion;
        bool optional{false};
        /// pluginStateText(), or "Not installed".
        QString state;
        PluginStatusTone tone{PluginStatusTone::Neutral};
    };

    /// What the detail pane of the Plugins settings page shows; empty texts
    /// are left out.
    struct PluginDetails
    {
        QString name;
        QString status;
        PluginStatusTone tone{PluginStatusTone::Neutral};
        QStringList tags;
        QString description;
        QString version;
        QString vendor;
        QString group;
        QString pluginId;
        std::vector<PluginDependencyDetails> dependencies;
        /// The names of the Plugins that depend on this one, sorted.
        QStringList dependents;
        QUrl projectUrl;
        QUrl docsUrl;
        QString copyright;
        QString license;
        QString libraryPath;
        /// The further reasons why the Plugin is Invalid or Incompatible.
        QStringList problems;
        /// Whether it declares that enabling or disabling it takes effect
        /// only after a restart.
        bool requiresRestart{false};
    };

    /// The details of @p record; @p all are every listed Plugin, for the
    /// dependencies and dependents, and @p groupTitle the translated group.
    [[nodiscard]] PluginDetails pluginDetails(
        const PluginRecord& record, const std::vector<PluginRecord>& all,
        const QString& groupTitle);
} // namespace aide::core

#endif // AIDE_PLUGIN_DETAILS_HPP
