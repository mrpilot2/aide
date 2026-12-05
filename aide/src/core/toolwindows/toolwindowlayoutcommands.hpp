#ifndef AIDE_TOOL_WINDOW_LAYOUT_COMMANDS_HPP
#define AIDE_TOOL_WINDOW_LAYOUT_COMMANDS_HPP

#include <QObject>
#include <QString>

#include <aide/actionregistryinterface.hpp>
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
     * Default and Save Current Layout as New are registered in the
     * ActionRegistry, so they appear in the Keymap. Custom lists the saved
     * layouts, checks the one applied last and offers Rename ▸ and Delete ▸;
     * it is rebuilt whenever it opens, so its entries depend on the user's
     * layout names and are not registered. Only built with Tool Windows on.
     */
    class ToolWindowLayoutCommands : public QObject
    {
        Q_OBJECT
    public:
        /// @p manager and @p prompt must outlive the commands.
        ToolWindowLayoutCommands(ActionRegistryInterfacePtr actionRegistry,
                                 ToolWindowManagerInterface& manager,
                                 ToolWindowLayoutNamePrompt& prompt);

    private:
        void saveAsNew();
        void rename(const QString& name);
        /// Why @p candidate can't name a layout now called @p current
        /// (empty for a new one); empty if it can.
        [[nodiscard]] QString nameProblem(const QString& candidate,
                                          const QString& current) const;
        void fillCustomMenu();
        void addLayoutEntries(
            QMenu* menu, void (ToolWindowLayoutCommands::*run)(const QString&),
            bool checkable);
        void apply(const QString& name);
        void remove(const QString& name);

        ActionRegistryInterfacePtr m_actionRegistry;
        ToolWindowManagerInterface& m_manager;
        ToolWindowLayoutNamePrompt& m_prompt;
        QAction* m_default{nullptr};
        QMenu* m_custom{nullptr};
    };
} // namespace aide::core

#endif // AIDE_TOOL_WINDOW_LAYOUT_COMMANDS_HPP
