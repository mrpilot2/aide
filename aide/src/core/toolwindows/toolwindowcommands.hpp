#ifndef AIDE_TOOL_WINDOW_COMMANDS_HPP
#define AIDE_TOOL_WINDOW_COMMANDS_HPP

#include <functional>
#include <optional>
#include <string>
#include <vector>

#include <QKeySequence>
#include <QObject>

#include <aide/actionregistryinterface.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/toolwindowmanagerinterface.hpp>

#include "toolwindowview.hpp"

class QAction;
class QMenu;

namespace aide::core
{
    /**
     * @brief The Window menu's Tool Window commands: the Active Tool Window
     * submenu and the Tool Windows submenu.
     *
     * Registers every command in the ActionRegistry, so it appears in the
     * Keymap, and adds it to the menus the main window created under
     * CONSTANTS().WINDOW_ACTIVE_TOOL_WINDOW and WINDOW_TOOL_WINDOWS. A
     * command is disabled while it doesn't apply. Only built with Tool
     * Windows on.
     *
     * Jump to Last Tool Window needs its own record of the last Active Tool
     * Window, because the Tool Window Manager forgets the Active Tool Window
     * when it is hidden.
     */
    class ToolWindowCommands : public QObject
    {
        Q_OBJECT
    public:
        /// @p manager and @p view must outlive the commands.
        ToolWindowCommands(ActionRegistryInterfacePtr actionRegistry,
                           ToolWindowManagerInterface& manager,
                           ToolWindowView& view);
        ~ToolWindowCommands() override;
        ToolWindowCommands(const ToolWindowCommands&)            = delete;
        ToolWindowCommands& operator=(const ToolWindowCommands&) = delete;
        ToolWindowCommands(ToolWindowCommands&&)                 = delete;
        ToolWindowCommands& operator=(ToolWindowCommands&&)      = delete;

    private:
        struct MoveToCommand
        {
            ToolWindowPlace place;
            QAction* action{nullptr};
        };

        struct ViewModeCommand
        {
            ToolWindowViewMode mode{ToolWindowViewMode::DockPinned};
            QAction* action{nullptr};
        };

        struct StretchCommand
        {
            ToolWindowStretch direction{ToolWindowStretch::Left};
            QAction* action{nullptr};
        };

        QAction* addCommand(QMenu* menu, const QString& text,
                            const HierarchicalId& id,
                            const std::vector<QKeySequence>& shortcuts,
                            const std::function<void()>& run);
        void createActiveToolWindowCommands(QMenu* menu);
        void createViewModeCommands(QMenu* menu);
        void createMoveToCommands(QMenu* menu);
        void createResizeCommands(QMenu* menu);
        void hideVisible(const std::function<bool(ToolWindowAnchor)>& where);
        [[nodiscard]] bool anyVisible(
            const std::function<bool(ToolWindowAnchor)>& where) const;
        void jumpToLastToolWindow();
        void moveActiveToolWindow(ToolWindowPlace place);
        void stretchActiveToolWindow(ToolWindowStretch direction);
        [[nodiscard]] std::optional<HierarchicalId> lastToolWindow() const;
        [[nodiscard]] std::optional<ToolWindowPlace> activePlace() const;
        void onActiveToolWindowChanged();
        void updateEnabledState();
        void fillToolWindowsMenu(QMenu* menu) const;

        ActionRegistryInterfacePtr m_actionRegistry;
        ToolWindowManagerInterface& m_manager;
        ToolWindowView& m_view;
        // The name() of the last Active Tool Window; a name, because a
        // Tool Window ID's levels may not outlive its registration.
        std::optional<std::string> m_lastToolWindow;

        QAction* m_hideActive{nullptr};
        QAction* m_hideSide{nullptr};
        QAction* m_hideBottom{nullptr};
        QAction* m_hideAll{nullptr};
        QAction* m_jumpToLast{nullptr};
        QAction* m_maximize{nullptr};
        std::vector<ViewModeCommand> m_viewMode;
        std::vector<MoveToCommand> m_moveTo;
        std::vector<StretchCommand> m_stretch;
    };
} // namespace aide::core

#endif // AIDE_TOOL_WINDOW_COMMANDS_HPP
