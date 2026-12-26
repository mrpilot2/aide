#include "enabledchoices.hpp"

#include <string>

#include <QVariant>

#include <aide/hierarchicalid.hpp>
#include <aide/pluginid.hpp>
#include <aide/settingsinterface.hpp>

using aide::HierarchicalId;
using aide::PluginId;
using aide::SettingsInterface;
using aide::core::EnabledChoices;

namespace
{
    // The result refers to @p id, which must outlive it.
    HierarchicalId keyOf(const std::string& id)
    {
        return HierarchicalId("PluginChoices")(id.c_str());
    }
} // namespace

EnabledChoices::EnabledChoices(SettingsInterface& settings)
    : m_settings{&settings}
{}

std::optional<bool> EnabledChoices::choice(const PluginId& id) const
{
    const auto idText = id.value().toStdString();
    const auto value  = m_settings->value(keyOf(idText));
    if (!value.isValid()) { return std::nullopt; }
    return value.toBool();
}

void EnabledChoices::save(const PluginId& id, bool enabled)
{
    const auto idText = id.value().toStdString();
    m_settings->setValue(keyOf(idText), enabled);
}
