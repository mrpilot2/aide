#ifndef AIDE_PLUGIN_CONTRIBUTIONS_HPP
#define AIDE_PLUGIN_CONTRIBUTIONS_HPP

#include <functional>
#include <optional>
#include <string>
#include <vector>

#include <QObject>
#include <QPointer>

#include <aide/actioncontributionsinterface.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/loggerinterface.hpp>
#include <aide/menucontributionsinterface.hpp>
#include <aide/menuentryhandle.hpp>
#include <aide/toolwindowcontributionsinterface.hpp>

class QThread;

namespace aide
{
    class ActionRegistryInterface;
    class ToolWindowManagerInterface;
} // namespace aide

namespace aide::core
{
    /**
     * @brief Passes what a Plugin adds on to the application's registries, and
     * remembers it to remove it again.
     *
     * Refuses IDs that don't belong to the Plugin, calls on other threads
     * than the one it was created on, and calls after removeAll().
     */
    class PluginContributions
        : public ActionContributionsInterface
        , public MenuContributionsInterface
        , public ToolWindowContributionsInterface
    {
    public:
        /// @param pluginId must outlive this object, like the registries.
        PluginContributions(const char* pluginId,
                            ActionRegistryInterface& actionRegistry,
                            ToolWindowManagerInterface& toolWindowManager,
                            LoggerPtr logger);

        /// Removes everything the Plugin added and accepts nothing more.
        void removeAll();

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

        bool registerToolWindow(const ToolWindowDescriptor& descriptor,
                                ToolWindowFactory factory) override;

        bool registerToolWindow(const ToolWindowDescriptor& descriptor,
                                QWidget* content) override;

        bool unregisterToolWindow(const HierarchicalId& id) override;

        [[nodiscard]] bool isRegistered(
            const HierarchicalId& id) const override;

        void activate(const HierarchicalId& id) override;
        void show(const HierarchicalId& id) override;
        void hide(const HierarchicalId& id) override;

        [[nodiscard]] bool isVisible(const HierarchicalId& id) const override;

        bool addTitleAction(const HierarchicalId& id, QAction* action) override;

        [[nodiscard]] MenuContainerInterface* optionsMenu(
            const HierarchicalId& id) override;

    private:
        /// Whether the plugin may add something now; logs an error if not.
        [[nodiscard]] bool canContribute() const;

        /// The same for something with the given ID.
        [[nodiscard]] bool canContribute(const HierarchicalId& id) const;

        /// Whether to remove what the plugin says: not again while or after
        /// removeAll() does, which is no error.
        [[nodiscard]] bool canRemove() const;

        [[nodiscard]] bool isOnGuiThread() const;

        /// Whether the ID starts with the Plugin ID; logs an error if not.
        [[nodiscard]] bool isOwn(const HierarchicalId& id) const;

        MenuEntryHandle remember(MenuEntryHandle entry);

        /// Remembers the Tool Window that @p add adds; returns whether it did.
        bool remember(const HierarchicalId& toolWindow,
                      const std::function<bool()>& add);

        /// Remembers something that belongs to a Tool Window of the plugin, to
        /// destroy it before the plugin object.
        void watch(QObject* object);

        const char* m_pluginId;
        ActionRegistryInterface& m_actionRegistry;
        ToolWindowManagerInterface& m_toolWindowManager;
        LoggerPtr m_logger;
        // The application uses plugins on the GUI thread only.
        const QThread* m_guiThread;
        bool m_open{true};
        std::vector<HierarchicalId> m_actions;
        std::vector<MenuEntryHandle> m_menuEntries;
        std::vector<HierarchicalId> m_toolWindows;
        std::vector<QPointer<QObject>> m_inToolWindows;
    };
} // namespace aide::core

#endif // AIDE_PLUGIN_CONTRIBUTIONS_HPP
