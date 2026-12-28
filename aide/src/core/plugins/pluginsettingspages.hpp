#ifndef AIDE_PLUGIN_SETTINGS_PAGES_HPP
#define AIDE_PLUGIN_SETTINGS_PAGES_HPP

#include <vector>

#include <aide/settingspagecontributionsinterface.hpp>

namespace aide::core
{
    class ContributionGate;
    class SettingsPageRegistry;

    /// Passes a Plugin's settings pages on to the registry, and remembers
    /// them to remove them again.
    class PluginSettingsPages : public SettingsPageContributionsInterface
    {
    public:
        /// @param gate and @p registry must outlive this object.
        PluginSettingsPages(const ContributionGate& gate,
                            SettingsPageRegistry& registry);

        /// Removes the Plugin's pages. Close the gate before.
        void removeAll();

        bool addPage(SettingsPagePtr page) override;

        bool removePage(const HierarchicalId& group) override;

    private:
        const ContributionGate& m_gate;
        SettingsPageRegistry& m_registry;
        std::vector<HierarchicalId> m_groups;
    };
} // namespace aide::core

#endif // AIDE_PLUGIN_SETTINGS_PAGES_HPP
