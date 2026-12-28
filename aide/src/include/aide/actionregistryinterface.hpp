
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

#include <aide/actioncontributionsinterface.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/menucontainerinterface.hpp>
#include <aide/menucontributionsinterface.hpp>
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

    /**
     * @brief All actions and menus of the application. The functions Plugins
     * may use too are in the base classes.
     */
    class ActionRegistryInterface
        : public ActionContributionsInterface
        , public MenuContributionsInterface
    {
    public:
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
    };

    using ActionRegistryInterfacePtr = std::shared_ptr<ActionRegistryInterface>;
} // namespace aide

#endif // AIDE_ACTION_REGISTRY_INTERFACE_HPP
