#include "pluginclosechecks.hpp"

#include <exception>
#include <format>
#include <ranges>
#include <utility>

#include "contributiongate.hpp"
#include "mainwindow/closecheckregistry.hpp"

using aide::CloseCheckHandle;
using aide::core::PluginCloseChecks;

PluginCloseChecks::PluginCloseChecks(const ContributionGate& gate,
                                     CloseCheckRegistry& registry,
                                     std::uint64_t precedence,
                                     const char* pluginId, LoggerPtr logger)
    : m_gate{gate}
    , m_registry{registry}
    , m_precedence{precedence}
    , m_pluginId{pluginId}
    , m_logger{std::move(logger)}
{}

void PluginCloseChecks::removeAll()
{
    for (const auto handle : std::views::reverse(m_handles)) {
        m_registry.unregisterCloseCheck(handle);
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

    // Catches here, to name the plugin in the log.
    const auto handle = m_registry.registerCloseCheck(
        [check = std::move(check), pluginId = m_pluginId, logger = m_logger]() {
            try {
                return check();
            }
            catch (const std::exception& e) {
                logger->error(
                    "A Close Check of plugin {} threw an exception and counts "
                    "as \"go on\": {}",
                    pluginId, e.what());
            }
            catch (...) {
                logger->error(
                    "A Close Check of plugin {} threw an unknown exception "
                    "and counts as \"go on\"",
                    pluginId);
            }
            return CloseCheckAnswer::GoOn;
        },
        m_precedence);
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
