#include "pluginsettings.hpp"

#include <QVariant>

using aide::HierarchicalId;
using aide::SettingsInterface;
using aide::core::PluginSettings;

PluginSettings::PluginSettings(SettingsInterface& store, const char* pluginId)
    : m_store{store}
    , m_group{HierarchicalId("Plugins")(pluginId)}
{}

void PluginSettings::setValue(const HierarchicalId& key, const QVariant& value)
{
    m_store.setValue(keyInStore(key), value);
}

QVariant PluginSettings::value(const HierarchicalId& key)
{
    return m_store.value(keyInStore(key));
}

QVariant PluginSettings::value(const HierarchicalId& key,
                               const QVariant& defaultValue)
{
    return m_store.value(keyInStore(key), defaultValue);
}

void PluginSettings::removeKey(const HierarchicalId& key)
{
    m_store.removeKey(keyInStore(key));
}

void PluginSettings::save()
{
    m_store.save();
}

void PluginSettings::load()
{
    m_store.load();
}

HierarchicalId PluginSettings::keyInStore(const HierarchicalId& key) const
{
    auto result = m_group;
    for (const auto* level : key) {
        result.addLevel(level);
    }
    return result;
}
