#include <QFileInfo>

#include <aide/pluginrecord.hpp>

using aide::PluginRecord;

QString PluginRecord::displayName() const
{
    if (!descriptor.name().isEmpty()) { return descriptor.name(); }
    return libraryPath.isEmpty() ? descriptor.id().value()
                                 : QFileInfo{libraryPath}.fileName();
}
