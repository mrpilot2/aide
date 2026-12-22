#include "aide/settings/settingspageregistry.hpp"

#include <algorithm>
#include <stdexcept>

#include <aide/hierarchicalid.hpp>

using aide::HierarchicalId;
using aide::core::SettingsPageList;
using aide::core::SettingsPagePtr;
using aide::core::SettingsPageRegistry;

void SettingsPageRegistry::addPage(SettingsPagePtr page)
{
    auto group = page->group();
    if (std::ranges::find_if(m_settingsPages, [group](const auto& elem) {
            return group == elem->group();
        }) != m_settingsPages.end()) {
        throw std::invalid_argument(
            "SettingsPageRegistry: duplicate registration for group " +
            page->group().name() + " detected.");
    }
    m_settingsPages.push_back(page);

    emit pageAdded(std::move(page));
}

bool SettingsPageRegistry::removePage(const HierarchicalId& group)
{
    const auto it = std::ranges::find_if(
        m_settingsPages,
        [&group](const auto& elem) { return group == elem->group(); });
    if (it == m_settingsPages.end()) { return false; }

    auto page = *it;
    m_settingsPages.erase(it);

    emit pageRemoved(std::move(page));
    return true;
}

const SettingsPageList& SettingsPageRegistry::settingsPages() const
{
    return m_settingsPages;
}
