#ifndef AIDE_SETTINGS_PAGE_CONTRIBUTIONS_INTERFACE_HPP
#define AIDE_SETTINGS_PAGE_CONTRIBUTIONS_INTERFACE_HPP

#include <aide/settings/settingspage.hpp>

namespace aide
{
    class HierarchicalId;

    /**
     * @brief Adds pages to the Settings dialog and removes them: what a
     * Plugin can do with the core::SettingsPageRegistry.
     */
    class SettingsPageContributionsInterface
    {
    public:
        virtual ~SettingsPageContributionsInterface() = default;

        /**
         * @brief Adds @p page; an open Settings dialog shows it at once.
         *
         * @return false, adding nothing and logging an error, when a page
         *         with the same group is already registered: the first
         *         registration keeps it. The same for the group of aIDE's
         *         Plugins page, constants::Constants::SETTINGS_PLUGINS.
         */
        virtual bool addPage(core::SettingsPagePtr page) = 0;

        /**
         * @brief Removes the page that this interface added for @p group;
         * an open Settings dialog drops it at once.
         *
         * @return false when no such page is registered.
         */
        virtual bool removePage(const HierarchicalId& group) = 0;
    };
} // namespace aide

#endif // AIDE_SETTINGS_PAGE_CONTRIBUTIONS_INTERFACE_HPP
