
#ifndef AIDE_ACTION_REGISTRY_INTERFACE_HPP
#define AIDE_ACTION_REGISTRY_INTERFACE_HPP

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <QKeySequence>
#include <QList>
#include <QPointer>

#include <aide/hierarchicalid.hpp>
#include <aide/menucontainerinterface.hpp>
#include <aide/menuentryhandle.hpp>

class QAction;
class QKeySequence;
class QString;
class QWidget;

namespace aide
{
    struct Action
    {
        QPointer<QAction> action;
        std::string description;
        QList<QKeySequence> defaultKeySequences;
        QList<QKeySequence> keySequences;

        [[nodiscard]] QList<QKeySequence> getActiveKeySequences() const
        {
            return keySequences.isEmpty() ? defaultKeySequences : keySequences;
        }

        static bool areKeySequencesTheSame(const QList<QKeySequence>& lhs,
                                           const QList<QKeySequence>& rhs)
        {
            if ((lhs.size() == 1 && lhs.at(0).isEmpty() && rhs.isEmpty()) ||
                (rhs.size() == 1 && rhs.at(0).isEmpty() && lhs.isEmpty())) {
                return true;
            }

            return lhs == rhs;
        }
    };

    class ActionRegistryInterface
    {
    public:
        virtual ~ActionRegistryInterface() = default;

        virtual void registerAction(QAction* action,
                                    const HierarchicalId& uniqueId) = 0;

        virtual void registerAction(QAction* action,
                                    const HierarchicalId& uniqueId,
                                    std::string description) = 0;

        virtual void registerAction(
            QAction* action, const HierarchicalId& uniqueId,
            const std::vector<QKeySequence>& defaultKeySequences) = 0;

        virtual void registerAction(
            QAction* action, const HierarchicalId& uniqueId,
            std::string description,
            const std::vector<QKeySequence>& defaultKeySequences) = 0;

        /**
         * @brief Removes the action registered under @p uniqueId from the
         * registry and from every menu and toolbar it was added to, by
         * whatever means; does nothing if there is none.
         *
         * The QAction itself is not deleted. A shortcut the user set in the
         * Keymap stays stored, so registering the ID again restores it.
         */
        virtual void unregisterAction(const HierarchicalId& uniqueId) = 0;

        virtual void modifyShortcutsForAction(
            HierarchicalId id, const QList<QKeySequence>& shortcuts) = 0;

        [[nodiscard]] virtual const std::map<HierarchicalId, Action>& actions()
            const = 0;

        [[nodiscard]] virtual std::optional<QAction*> action(
            const HierarchicalId& id) const = 0;

        virtual MenuContainerInterface* createMenu(
            const aide::HierarchicalId& uniqueId) = 0;

        virtual MenuContainerInterface* createMenu(
            const HierarchicalId& uniqueId, QWidget* parent) = 0;

        [[nodiscard]] virtual std::optional<MenuContainerInterface*>
        getMenuContainer(const HierarchicalId& uniqueId) const = 0;

        [[nodiscard]] virtual const std::map<HierarchicalId,
                                             MenuContainerInterfacePtr>&
        menus() const = 0;

        /**
         * @name Adding to existing menus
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
        ///@{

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
        ///@}
    };

    using ActionRegistryInterfacePtr = std::shared_ptr<ActionRegistryInterface>;
} // namespace aide

#endif // AIDE_ACTION_REGISTRY_INTERFACE_HPP
