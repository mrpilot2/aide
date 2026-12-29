#include "plugindetails.hpp"

#include <algorithm>

#include <QCoreApplication>

using aide::PluginDependency;
using aide::PluginRecord;
using aide::core::PluginDependencyDetails;
using aide::core::PluginDetails;
using aide::core::PluginStatusTone;

namespace
{
    PluginDependencyDetails dependencyDetails(
        const PluginDependency& dependency,
        const std::vector<PluginRecord>& all)
    {
        PluginDependencyDetails details{
            .name           = aide::core::pluginName(dependency.id, all),
            .minimumVersion = dependency.minimumVersion,
            .optional       = dependency.optional,
            .state          = {},
            .tone           = PluginStatusTone::Neutral};
        const auto it =
            std::ranges::find_if(all, [&dependency](const auto& record) {
                return record.descriptor.id() == dependency.id;
            });
        if (it == all.end() || it->libraryPath.isEmpty()) {
            details.state = QCoreApplication::translate(
                "aide::core::PluginStatus", "Not installed");
            details.tone = dependency.optional ? PluginStatusTone::Neutral
                                               : PluginStatusTone::Warning;
        } else {
            details.state = aide::core::pluginStateText(*it);
            details.tone  = aide::core::pluginStatusTone(*it);
        }
        return details;
    }

    QStringList dependents(const PluginRecord& record,
                           const std::vector<PluginRecord>& all)
    {
        QStringList names;
        for (const auto& other : all) {
            if (std::ranges::any_of(other.descriptor.dependencies(),
                                    [&record](const auto& dependency) {
                                        return dependency.id ==
                                               record.descriptor.id();
                                    })) {
                names << other.displayName();
            }
        }
        std::ranges::sort(names, [](const QString& lhs, const QString& rhs) {
            return lhs.localeAwareCompare(rhs) < 0;
        });
        return names;
    }
} // namespace

PluginDetails aide::core::pluginDetails(const PluginRecord& record,
                                        const std::vector<PluginRecord>& all,
                                        const QString& groupTitle)
{
    const auto& descriptor = record.descriptor;
    PluginDetails details{.name            = record.displayName(),
                          .status          = pluginStatusText(record),
                          .tone            = pluginStatusTone(record),
                          .tags            = pluginTags(record, all),
                          .description     = descriptor.description(),
                          .version         = descriptor.version().toString(),
                          .vendor          = descriptor.vendor(),
                          .group           = groupTitle,
                          .pluginId        = descriptor.id().value(),
                          .dependencies    = {},
                          .dependents      = dependents(record, all),
                          .projectUrl      = descriptor.projectUrl(),
                          .docsUrl         = descriptor.docsUrl(),
                          .copyright       = descriptor.copyright(),
                          .license         = descriptor.license(),
                          .libraryPath     = record.libraryPath,
                          .problems        = record.details,
                          .requiresRestart = record.restartRequired};
    details.dependencies.reserve(descriptor.dependencies().size());
    for (const auto& dependency : descriptor.dependencies()) {
        details.dependencies.push_back(dependencyDetails(dependency, all));
    }
    return details;
}
