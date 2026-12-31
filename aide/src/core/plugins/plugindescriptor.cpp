#include <utility>

#include <aide/plugindescriptor.hpp>

using aide::PluginDependency;
using aide::PluginDescriptor;
using aide::PluginId;

struct PluginDescriptor::Data
{
    PluginId id;
    QString name;
    QVersionNumber version;
    QString vendor;
    OptionalFields optional;
};

PluginDescriptor::PluginDescriptor(PluginId id, QString name,
                                   QVersionNumber version, QString vendor,
                                   OptionalFields optional)
    : m_data{
          std::make_shared<const Data>(Data{.id       = std::move(id),
                                            .name     = std::move(name),
                                            .version  = std::move(version),
                                            .vendor   = std::move(vendor),
                                            .optional = std::move(optional)})}
{}

PluginDescriptor::PluginDescriptor(PluginId id, QString name,
                                   QVersionNumber version, QString vendor)
    : PluginDescriptor{std::move(id), std::move(name), std::move(version),
                       std::move(vendor), OptionalFields{}}
{}

const PluginId& PluginDescriptor::id() const
{
    return m_data->id;
}

const QString& PluginDescriptor::name() const
{
    return m_data->name;
}

const QVersionNumber& PluginDescriptor::version() const
{
    return m_data->version;
}

const QString& PluginDescriptor::vendor() const
{
    return m_data->vendor;
}

const QString& PluginDescriptor::description() const
{
    return m_data->optional.description;
}

const QString& PluginDescriptor::group() const
{
    return m_data->optional.group;
}

const QUrl& PluginDescriptor::projectUrl() const
{
    return m_data->optional.projectUrl;
}

const QUrl& PluginDescriptor::docsUrl() const
{
    return m_data->optional.docsUrl;
}

const QUrl& PluginDescriptor::helpBaseUrl() const
{
    return m_data->optional.helpBaseUrl;
}

const QString& PluginDescriptor::copyright() const
{
    return m_data->optional.copyright;
}

const QString& PluginDescriptor::license() const
{
    return m_data->optional.license;
}

const std::vector<PluginDependency>& PluginDescriptor::dependencies() const
{
    return m_data->optional.dependencies;
}

bool PluginDescriptor::requiresRestart() const
{
    return m_data->optional.requiresRestart;
}

bool PluginDependency::accepts(const QVersionNumber& version) const
{
    if (minimumVersion.isNull()) { return true; }
    return version.majorVersion() == minimumVersion.majorVersion() &&
           version >= minimumVersion;
}
