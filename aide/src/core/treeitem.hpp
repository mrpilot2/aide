#ifndef AIDE_TREE_ITEM_HPP
#define AIDE_TREE_ITEM_HPP

#include <memory>
#include <vector>

#include <QVariant>

namespace aide::core
{
    class TreeItem;

    using TreeItemPtr = std::shared_ptr<TreeItem>;

    class TreeItem
    {
    public:
        explicit TreeItem(std::vector<QVariant> data,
                          const TreeItemPtr& parent = nullptr);

        void appendChild(TreeItemPtr child);

        void removeAllChildren();

        void setHiddenUserData(QVariant data);

        [[nodiscard]] QVariant getHiddenUserData() const;

        TreeItemPtr child(size_t row);
        [[nodiscard]] size_t childCount() const;
        [[nodiscard]] size_t columnCount() const;
        [[nodiscard]] QVariant data(size_t column) const;
        bool setData(size_t column, const QVariant& data);
        [[nodiscard]] int64_t row() const;
        [[nodiscard]] std::weak_ptr<TreeItem> parent() const;

    private:
        std::vector<TreeItemPtr> m_childItems;
        std::vector<QVariant> m_itemData;
        std::weak_ptr<TreeItem> m_parentItem;

        QVariant m_hiddenUserData;
    };
} // namespace aide::core

#endif // AIDE_TREE_ITEM_HPP
