#ifndef AIDE_TOOL_WINDOW_LAYOUT_COMMANDS_HPP
#define AIDE_TOOL_WINDOW_LAYOUT_COMMANDS_HPP

#include <map>
#include <memory>
#include <string>

#include <QObject>
#include <QString>

#include <aide/actionregistryinterface.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/toolwindowmanagerinterface.hpp>

#include "toolwindowlayoutnameprompt.hpp"

class QAction;
class QMenu;

namespace aide::core
{
    /**
     * @brief The Window menu's Layouts submenu: Default, Custom ▸ and Save
     * Current Layout as New….
     *
     * All entries are actions registered in the ActionRegistry, so they
     * appear in the Keymap. Custom lists one entry per saved layout, checks
     * the one applied last and offers Rename ▸ and Delete ▸ with one entry
     * per layout as well. A layout's entries have IDs derived from its name
     * under CONSTANTS().LAYOUTS_CUSTOM, LAYOUTS_CUSTOM_RENAME and
     * LAYOUTS_CUSTOM_DELETE; they are registered and unregistered as layouts
     * are saved, renamed and deleted, and a shortcut the user gives one
     * follows the layout through a rename. The menus are the ActionRegistry's.
     * Only built with Tool Windows on.
     */
    class ToolWindowLayoutCommands : public QObject
    {
        Q_OBJECT
    public:
        /// @p manager and @p prompt must outlive the commands.
        ToolWindowLayoutCommands(ActionRegistryInterfacePtr actionRegistry,
                                 ToolWindowManagerInterface& manager,
                                 ToolWindowLayoutNamePrompt& prompt);
        ~ToolWindowLayoutCommands() override;
        ToolWindowLayoutCommands(const ToolWindowLayoutCommands&) = delete;
        ToolWindowLayoutCommands& operator=(const ToolWindowLayoutCommands&) =
            delete;
        ToolWindowLayoutCommands(ToolWindowLayoutCommands&&) = delete;
        ToolWindowLayoutCommands& operator=(ToolWindowLayoutCommands&&) =
            delete;

        /**
         * @brief The ID level of layout @p name: the name itself, with "/"
         * (which would add a level) replaced by "∕" (U+2215).
         */
        [[nodiscard]] static std::string idLevel(const QString& name);

    private:
        // The registered entries of one saved layout. Allocated on its own,
        // so the IDs' levels, which point into level, stay put.
        struct LayoutEntry
        {
            std::string level;
            QAction* apply{nullptr};
            QAction* rename{nullptr};
            QAction* remove{nullptr};
        };

        void saveAsNew();
        void rename(const QString& name);
        /// Why @p candidate can't name a layout now called @p current
        /// (empty for a new one); empty if it can.
        [[nodiscard]] QString nameProblem(const QString& candidate,
                                          const QString& current) const;
        void apply(const QString& name);
        void remove(const QString& name);

        /// Registers and unregisters entries until there is one per saved
        /// layout, and fills Custom and its submenus.
        void syncLayouts();
        void addEntry(const QString& name);
        /// Unregisters the entries of @p name; returns the shortcuts the
        /// user gave its Custom entry.
        QList<QKeySequence> removeEntry(const QString& name);
        void fillCustomMenus();
        void updateChecks();
        QAction* registerEntry(
            const HierarchicalId& id, const QString& name,
            void (ToolWindowLayoutCommands::*run)(const QString&));
        [[nodiscard]] static HierarchicalId applyId(const LayoutEntry& entry);
        [[nodiscard]] static HierarchicalId renameId(const LayoutEntry& entry);
        [[nodiscard]] static HierarchicalId removeId(const LayoutEntry& entry);

        ActionRegistryInterfacePtr m_actionRegistry;
        ToolWindowManagerInterface& m_manager;
        ToolWindowLayoutNamePrompt& m_prompt;
        QAction* m_default{nullptr};
        QAction* m_noLayouts{nullptr};
        QMenu* m_custom{nullptr};
        QMenu* m_renameMenu{nullptr};
        QMenu* m_deleteMenu{nullptr};
        std::map<QString, std::unique_ptr<LayoutEntry>> m_entries;
    };
} // namespace aide::core

#endif // AIDE_TOOL_WINDOW_LAYOUT_COMMANDS_HPP
