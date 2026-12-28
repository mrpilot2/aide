#ifndef AIDE_ACTION_CONTRIBUTIONS_INTERFACE_HPP
#define AIDE_ACTION_CONTRIBUTIONS_INTERFACE_HPP

#include <string>
#include <vector>

#include <QKeySequence>

#include <aide/hierarchicalid.hpp>

class QAction;

namespace aide
{
    /**
     * @brief Adds actions to the application and removes them again: the part
     * of the ActionRegistryInterface that is open to Plugins too.
     */
    class ActionContributionsInterface
    {
    public:
        virtual ~ActionContributionsInterface() = default;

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
    };
} // namespace aide

#endif // AIDE_ACTION_CONTRIBUTIONS_INTERFACE_HPP
