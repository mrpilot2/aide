#ifndef AIDE_TOOL_WINDOW_OPTIONS_MENU_HPP
#define AIDE_TOOL_WINDOW_OPTIONS_MENU_HPP

#include <array>
#include <functional>
#include <memory>
#include <optional>

#include <QKeySequence>
#include <QObject>
#include <QPointer>

#include <aide/hierarchicalid.hpp>
#include <aide/toolwindowdescriptor.hpp>

#include "actions/menucontainer.hpp"
#include "toolwindows/toolwindowview.hpp"

class QAction;
class QMenu;
class QPoint;
class QWidget;

namespace aide::gui
{
    /**
     * @brief The options menu of one Tool Window: what its "⋮" button and a
     * right-click on its title bar open.
     *
     * It is filled each time it opens: the client's entries (clientMenu()),
     * a separator, View Mode, Move To, Resize, Remove from Sidebar and, while
     * enabled, Help. What the user picks goes to the handlers.
     */
    class ToolWindowOptionsMenu : public QObject
    {
        Q_OBJECT
    public:
        /// What the menu shows checked, left out or as shortcuts.
        struct State
        {
            ToolWindowViewMode viewMode{ToolWindowViewMode::DockPinned};
            /// The current place, which Move To leaves out.
            std::optional<core::ToolWindowPlace> place;
            /// The Window menu's Resize shortcuts, in the order of
            /// core::ToolWindowStretch; shown only.
            std::array<QKeySequence, core::TOOL_WINDOW_STRETCH_COUNT>
                stretchShortcuts;
        };

        struct Handlers
        {
            std::function<State()> state;
            std::function<void(ToolWindowViewMode)> changeViewMode;
            std::function<void(core::ToolWindowPlace)> moveTo;
            std::function<void(core::ToolWindowStretch)> stretch;
            std::function<void()> removeFromBar;
            std::function<void()> help;
        };

        /// The menus and actions belong to @p owner, the Tool Window's dock
        /// widget.
        ToolWindowOptionsMenu(const HierarchicalId& id, QWidget& owner,
                              Handlers handlers);
        ~ToolWindowOptionsMenu() override;
        ToolWindowOptionsMenu(const ToolWindowOptionsMenu&)            = delete;
        ToolWindowOptionsMenu& operator=(const ToolWindowOptionsMenu&) = delete;
        ToolWindowOptionsMenu(ToolWindowOptionsMenu&&)                 = delete;
        ToolWindowOptionsMenu& operator=(ToolWindowOptionsMenu&&)      = delete;

        /// The "⋮" title bar action; its menu is the options menu.
        [[nodiscard]] QAction* action() const;
        /// The client's part, which comes first.
        [[nodiscard]] MenuContainerInterface* clientMenu() const;
        /// Adds Help as the last entry, or leaves it out.
        void setHelpEnabled(bool enabled);
        /// Opens the options menu at @p globalPos.
        void popup(const QPoint& globalPos) const;

    private:
        void fill();
        void fillViewModeMenu(const State& state);
        void fillMoveToMenu(const State& state);
        void fillResizeMenu(const State& state) const;
        void createResizeMenu(QWidget& owner);

        Handlers m_handlers;
        std::unique_ptr<MenuContainer> m_clientMenu;
        QPointer<QAction> m_action;
        QPointer<QMenu> m_viewModeMenu;
        QPointer<QMenu> m_moveToMenu;
        // Its entries are in the order of core::ToolWindowStretch.
        QPointer<QMenu> m_resizeMenu;
        QPointer<QAction> m_removeFromBar;
        QPointer<QAction> m_help;
        bool m_helpEnabled{false};
    };
} // namespace aide::gui

#endif // AIDE_TOOL_WINDOW_OPTIONS_MENU_HPP
