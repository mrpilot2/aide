#include <utility>

#include <aide/plugindescriptor.hpp>

using aide::PluginDescriptor;
using aide::PluginId;

struct PluginDescriptor::Data
{
    PluginId id;
    QString name;
    QVersionNumber version;
    QString vendor;
};

PluginDescriptor::PluginDescriptor(PluginId id, QString name,
                                   QVersionNumber version, QString vendor)
    : m_data{std::make_shared<const Data>(Data{.id      = std::move(id),
                                               .name    = std::move(name),
                                               .version = std::move(version),
                                               .vendor  = std::move(vendor)})}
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
