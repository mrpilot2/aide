#ifndef AIDE_ACTION_REGISTRY_HPP
#define AIDE_ACTION_REGISTRY_HPP

#include <map>
#include <optional>
#include <variant>
#include <vector>

#include <QKeySequence>
#include <QPointer>
#include <QtGlobal>

#include <aide/actionregistryinterface.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/loggerinterface.hpp>

class QAction;
class QMenu;
class QString;
class QWidget;

namespace aide
{
    class SettingsInterface;

    class ActionRegistry : public ActionRegistryInterface
    {
    public:
        explicit ActionRegistry(SettingsInterface& settingsInterface,
                                LoggerPtr loggerInterface);

        void registerAction(QAction* action,
                            const HierarchicalId& uniqueId) override;

        void registerAction(QAction* action, const HierarchicalId& uniqueId,
                            std::string description) override;

        void registerAction(
            QAction* action, const HierarchicalId& uniqueId,
            const std::vector<QKeySequence>& defaultKeySequences) override;

        void registerAction(
            QAction* action, const HierarchicalId& uniqueId,
            std::string description,
            const std::vector<QKeySequence>& defaultKeySequences) override;

        void unregisterAction(const HierarchicalId& uniqueId) override;

        void modifyShortcutsForAction(
            HierarchicalId id, const QList<QKeySequence>& shortcuts) override;

        [[nodiscard]] const std::map<HierarchicalId, Action>& actions()
            const override;

        [[nodiscard]] std::optional<QAction*> action(
            const HierarchicalId& id) const override;

        MenuContainerInterface* createMenu(
            const aide::HierarchicalId& uniqueId) override;

        MenuContainerInterface* createMenu(const HierarchicalId& uniqueId,
                                           QWidget* parent) override;

        [[nodiscard]] std::optional<MenuContainerInterface*> getMenuContainer(
            const HierarchicalId& uniqueId) const override;

        [[nodiscard]] const std::map<HierarchicalId, MenuContainerInterfacePtr>&
        menus() const override;

        MenuEntryHandle addActionToMenu(
            const HierarchicalId& menuId, const HierarchicalId& actionId,
            const std::optional<HierarchicalId>& before) override;

        MenuEntryHandle addSeparatorToMenu(
            const HierarchicalId& menuId,
            const std::optional<HierarchicalId>& before) override;

        MenuEntryHandle addSubmenu(
            const HierarchicalId& menuId, const HierarchicalId& submenuId,
            const QString& title,
            const std::optional<HierarchicalId>& before) override;

        void removeFromMenu(MenuEntryHandle handle) override;

    private:
        // One thing added to an existing menu.
        struct MenuEntry
        {
            struct RegisteredAction
            {
            };
            struct Separator
            {
            };
            struct Submenu
            {
                HierarchicalId id;
            };

            HierarchicalId menuId;
            QPointer<QAction> action;
            std::variant<RegisteredAction, Separator, Submenu> kind;
        };

        [[nodiscard]] QMenu* findMenu(const HierarchicalId& menuId) const;

        // The action to insert before; nullptr for the end of the menu.
        [[nodiscard]] QAction* findActionToInsertBefore(
            const QMenu& menu, const HierarchicalId& menuId,
            const std::optional<HierarchicalId>& before) const;

        MenuEntryHandle recordMenuEntry(const MenuEntry& entry);

        void destroySubmenu(const HierarchicalId& submenuId);

        static std::string printKeySequences(
            const std::vector<QKeySequence>& keySequences);

        [[nodiscard]] QList<QKeySequence> loadUserKeySequences(
            const HierarchicalId& uniqueId) const;

        SettingsInterface& settings;

        LoggerPtr logger;
        std::map<HierarchicalId, Action> m_actions;

        std::map<HierarchicalId, MenuContainerInterfacePtr> m_menus;

        std::map<quint64, MenuEntry> m_menuEntries;
        quint64 m_lastMenuEntry{0};
    };
} // namespace aide

#endif // AIDE_ACTION_REGISTRY_HPP
