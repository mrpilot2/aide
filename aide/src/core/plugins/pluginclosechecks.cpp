#include "pluginclosechecks.hpp"

#include <format>
#include <ranges>
#include <utility>

#include "contributiongate.hpp"
#include "mainwindow/closecheckregistry.hpp"

using aide::CloseCheckHandle;
using aide::core::PluginCloseChecks;

PluginCloseChecks::PluginCloseChecks(const ContributionGate& gate,
                                     CloseCheckRegistry& registry,
                                     std::uint64_t precedence)
    : m_gate{gate}
    , m_registry{registry}
    , m_precedence{precedence}
{}

void PluginCloseChecks::removeAll()
{
    for (const auto handle : std::views::reverse(m_handles)) {
        // The client may have unregistered it.
        if (m_registry.isRegistered(handle)) {
            m_registry.unregisterCloseCheck(handle);
        }
    }
    m_handles.clear();
}

CloseCheckHandle PluginCloseChecks::registerCloseCheck(CloseCheck check)
{
    if (!m_gate.canContribute()) { return {}; }
    if (!check) {
        m_gate.refuse("an empty Close Check is not registered");
        return {};
    }

    const auto handle = m_registry.registerCloseCheck(
        std::move(check), m_precedence, m_gate.pluginId());
    m_handles.push_back(handle);
    return handle;
}

bool PluginCloseChecks::unregisterCloseCheck(CloseCheckHandle handle)
{
    if (!m_gate.canRemove()) { return false; }
    if (std::erase(m_handles, handle) == 0) {
        m_gate.refuse(std::format("it registered no Close Check with handle {}",
                                  handle.value));
        return false;
    }
    return m_registry.unregisterCloseCheck(handle);
}
