#ifndef AIDE_MENU_CONTRIBUTIONS_INTERFACE_HPP
#define AIDE_MENU_CONTRIBUTIONS_INTERFACE_HPP

#include <optional>

#include <aide/hierarchicalid.hpp>
#include <aide/menuentryhandle.hpp>

class QString;

namespace aide
{
    /**
     * @brief Adds to existing menus: the part of the ActionRegistryInterface
     * for menus that is open to Plugins too.
     *
     * These add to the menu created under `menuId` without needing its
     * QMenu. The new entry goes before the action registered under
     * `before`, or to the end of the menu when `before` is empty or that
     * action is not in the menu (the latter logs a warning).
     *
     * Each returns a handle for removeFromMenu(), or a
     * default-constructed one, with a logged warning, when nothing was
     * added, for example because there is no menu `menuId`.
     *
     * Don't add to the Tool Windows menu in the Window menu or to the
     * menus of saved Tool Window Layouts: aIDE empties and refills them,
     * which drops what others added.
     */
    class MenuContributionsInterface
    {
    public:
        virtual ~MenuContributionsInterface() = default;

        /**
         * @brief Adds the action registered under @p actionId.
         *
         * Adds nothing when that action is not registered or already in the
         * menu.
         */
        virtual MenuEntryHandle addActionToMenu(
            const HierarchicalId& menuId, const HierarchicalId& actionId,
            const std::optional<HierarchicalId>& before = std::nullopt) = 0;

        virtual MenuEntryHandle addSeparatorToMenu(
            const HierarchicalId& menuId,
            const std::optional<HierarchicalId>& before = std::nullopt) = 0;

        /**
         * @brief Creates the menu @p submenuId, shown as @p title, and adds
         * it as a submenu. Fill it through these functions too, with
         * @p submenuId as the menu ID.
         *
         * Adds nothing when there already is a menu @p submenuId.
         */
        virtual MenuEntryHandle addSubmenu(
            const HierarchicalId& menuId, const HierarchicalId& submenuId,
            const QString& title,
            const std::optional<HierarchicalId>& before = std::nullopt) = 0;

        /**
         * @brief Removes what the call that returned @p handle added, and
         * nothing else; does nothing if it is already gone.
         *
         * An action stays registered and in other menus. A submenu is
         * destroyed together with everything added to it through these
         * functions; actions in it stay registered.
         */
        virtual void removeFromMenu(MenuEntryHandle handle) = 0;
    };
} // namespace aide

#endif // AIDE_MENU_CONTRIBUTIONS_INTERFACE_HPP
