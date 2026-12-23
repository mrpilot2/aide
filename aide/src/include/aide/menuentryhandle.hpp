#ifndef AIDE_MENU_ENTRY_HANDLE_HPP
#define AIDE_MENU_ENTRY_HANDLE_HPP

#include <QtGlobal>

namespace aide
{
    /**
     * @brief Identifies one action, separator or submenu added to a menu with
     * ActionRegistryInterface::addActionToMenu(), addSeparatorToMenu() or
     * addSubmenu(), to remove it again with
     * ActionRegistryInterface::removeFromMenu().
     *
     * A default-constructed handle identifies nothing; the functions above
     * return one when they add nothing.
     */
    struct MenuEntryHandle
    {
        quint64 value{};

        bool operator==(const MenuEntryHandle& rhs) const = default;
    };
} // namespace aide

#endif // AIDE_MENU_ENTRY_HANDLE_HPP
