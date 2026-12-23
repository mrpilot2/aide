
#ifndef AIDE_KEY_MAP_TREE_MODEL_HPP
#define AIDE_KEY_MAP_TREE_MODEL_HPP

#include <optional>
#include <treeitem.hpp>
#include <treemodel.hpp>

#include <aide/actionregistryinterface.hpp>

class QMenu;

namespace aide::core
{
    class KeyMapTreeModel : public TreeModel
    {
        Q_OBJECT

    public:
        explicit KeyMapTreeModel(ActionRegistryInterfacePtr registry,
                                 QObject* parent = nullptr);

        [[nodiscard]] QVariant data(const QModelIndex& index,
                                    int role) const override;

        bool setData(const QModelIndex& index, const QVariant& value,
                     int role) override;

        [[nodiscard]] QVariant headerData(int section,
                                          Qt::Orientation orientation,
                                          int role) const override;

        [[nodiscard]] std::optional<Action> findCorrespondingAction(
            const QModelIndex& selectedIndex) const;

        [[nodiscard]] std::optional<TreeItemPtr> findItemForActionId(
            const HierarchicalId& id) const;

        [[nodiscard]] std::optional<QMenu*> findCorrespondingMenu(
            const QModelIndex& selectedIndex) const;

        [[nodiscard]] std::optional<QString> translatedLabel(
            const QModelIndex& index) const;

        void setupModelData();

        void notifyShortcutsChangedForId(const HierarchicalId& id,
                                         const QList<QKeySequence>& shortcuts);

    private:
        [[nodiscard]] bool isAnyUserSelectedKeySequencesInGroup(
            const QModelIndex& index) const;

        static std::optional<TreeItemPtr> existingTreeItemForId(
            const aide::core::TreeItemPtr& current, const char* const& id);

        [[nodiscard]] static std::optional<TreeItemPtr>
        recursivelyFindItemForActionId(TreeItemPtr item,
                                       const HierarchicalId& id);

        ActionRegistryInterfacePtr actionRegistry;
    };
} // namespace aide::core

#endif // AIDE_KEY_MAP_TREE_MODEL_HPP
