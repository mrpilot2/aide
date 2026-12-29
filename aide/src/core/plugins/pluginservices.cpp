#include "pluginservices.hpp"

#include <format>
#include <utility>

#include <string_view>

#include "contributiongate.hpp"
#include "serviceregistry.hpp"

using aide::ServiceId;
using aide::core::PluginServices;

PluginServices::PluginServices(const ContributionGate& gate,
                               ServiceRegistry& registry,
                               std::set<std::string, std::less<>> dependencies)
    : m_gate{gate}
    , m_registry{registry}
    , m_dependencies{std::move(dependencies)}
{}

void PluginServices::endStart()
{
    m_starting = false;
}

void PluginServices::removeAll()
{
    m_registry.withdraw(m_gate.pluginId());
}

bool PluginServices::publishService(const ServiceId& id, void* service)
{
    if (const auto why = m_gate.whyClosed()) {
        m_gate.refuse(std::format("it can't publish Service {} version {}: {}",
                                  id.id, id.version, *why));
        return false;
    }
    if (!m_starting) {
        m_gate.refuse(std::format(
            "it can publish Services, such as {}, only during its start()",
            id.id));
        return false;
    }
    const std::string_view pluginId{m_gate.pluginId()};
    if (!(id.id == pluginId ||
          (id.id.starts_with(pluginId) &&
           id.id.substr(pluginId.size()).starts_with('.')))) {
        m_gate.refuse(std::format(
            R"(the ID of the Service "{}" doesn't start with its Plugin ID)",
            id.id));
        return false;
    }
    return m_registry.publishForPlugin(id, service, pluginId);
}

void* PluginServices::findService(const ServiceId& id)
{
    if (const auto why = m_gate.whyClosed()) {
        m_gate.refuse(std::format("it found no Service {} version {}: {}",
                                  id.id, id.version, *why));
        return nullptr;
    }
    return m_registry.find(id, m_gate.pluginId(), m_dependencies);
}
