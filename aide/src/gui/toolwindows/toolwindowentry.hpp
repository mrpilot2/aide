#ifndef AIDE_TOOL_WINDOW_ENTRY_HPP
#define AIDE_TOOL_WINDOW_ENTRY_HPP

#include <DockWidget.h>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include <QPointer>

#include <aide/hierarchicalid.hpp>
#include <aide/toolwindowdescriptor.hpp>

#include "toolwindowbarbutton.hpp"
#include "toolwindowoptionsmenu.hpp"
#include "toolwindows/toolwindowview.hpp"

class QAction;

namespace aide::gui
{
    /// Whether @p mode shows a Tool Window in a floating window.
    inline bool isFloating(ToolWindowViewMode mode)
    {
        return mode == ToolWindowViewMode::Float ||
               mode == ToolWindowViewMode::Window;
    }

    /**
     * @brief What DockingToolWindowView keeps for one registered Tool
     * Window: its ADS dock widget, title bar, bar button, sizes and how it is
     * placed. gui-private; the pieces of the view share it.
     */
    struct ToolWindowEntry
    {
        /// The Tool Window's button on a Tool Window Bar.
        struct Bar
        {
            QPointer<ToolWindowBarButton> button;
            /// The place whose bar shows the button.
            core::ToolWindowPlace place;
            /// False after "Remove from Sidebar".
            bool onBar{true};
        };

        /// Sizes across the Anchor (width at the sides, height at Bottom).
        struct Sizes
        {
            /// To apply when the Tool Window is next laid out.
            std::optional<int> pending;
            /// The size it had when it was last shown.
            std::optional<int> last;
        };

        ToolWindowEntry(HierarchicalId toolWindowId, ads::CDockWidget* widget)
            : id{std::move(toolWindowId)}
            , dockWidget{widget}
        {}
        ~ToolWindowEntry()                                     = default;
        ToolWindowEntry(const ToolWindowEntry&)                = delete;
        ToolWindowEntry& operator=(const ToolWindowEntry&)     = delete;
        ToolWindowEntry(ToolWindowEntry&&) noexcept            = default;
        ToolWindowEntry& operator=(ToolWindowEntry&&) noexcept = default;

        HierarchicalId id;
        QPointer<ads::CDockWidget> dockWidget;
        QPointer<QAction> activateAction;
        QPointer<QAction> hideAction;
        std::vector<QPointer<QAction>> titleActions;
        std::unique_ptr<ToolWindowOptionsMenu> options;
        Bar bar;
        Sizes size;
        bool visible{false};
        /// Where it is placed in ADS; empty while it isn't.
        std::optional<core::ToolWindowPlace> place;
        ToolWindowViewMode viewMode{ToolWindowViewMode::DockPinned};
        /// How it is placed in ADS while place is set.
        ToolWindowViewMode placedMode{ToolWindowViewMode::DockPinned};
    };
} // namespace aide::gui

#endif // AIDE_TOOL_WINDOW_ENTRY_HPP
