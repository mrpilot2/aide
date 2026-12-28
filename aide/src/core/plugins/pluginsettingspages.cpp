#include "pluginsettingspages.hpp"

#include <algorithm>
#include <format>
#include <ranges>
#include <utility>

#include <aide/aideconstants.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/settings/settingspageregistry.hpp>

#include "contributiongate.hpp"

using aide::HierarchicalId;
using aide::core::PluginSettingsPages;
using aide::core::SettingsPagePtr;

PluginSettingsPages::PluginSettingsPages(const ContributionGate& gate,
                                         SettingsPageRegistry& registry)
    : m_gate{gate}
    , m_registry{registry}
{}

void PluginSettingsPages::removeAll()
{
    for (const auto& group : std::views::reverse(m_groups)) {
        m_registry.removePage(group);
    }
    m_groups.clear();
}

bool PluginSettingsPages::addPage(SettingsPagePtr page)
{
    if (page == nullptr || !m_gate.canContribute()) { return false; }

    const auto& group = page->group();
    if (group == constants::CONSTANTS().SETTINGS_PLUGINS) {
        m_gate.refuse(R"(the settings page group "Plugins" is aIDE's)");
        return false;
    }
    if (std::ranges::any_of(m_registry.settingsPages(),
                            [&group](const auto& registered) {
                                return registered->group() == group;
                            })) {
        m_gate.refuse(
            std::format(R"(the settings page group "{}" already has a page)",
                        group.name()));
        return false;
    }

    m_groups.push_back(group);
    m_registry.addPage(std::move(page));
    return true;
}

bool PluginSettingsPages::removePage(const HierarchicalId& group)
{
    if (!m_gate.canRemove()) { return false; }
    if (std::erase(m_groups, group) == 0) {
        m_gate.refuse(
            std::format(R"(it didn't add a settings page for the group "{}")",
                        group.name()));
        return false;
    }
    return m_registry.removePage(group);
}
