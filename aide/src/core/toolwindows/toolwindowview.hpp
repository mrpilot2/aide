#ifndef AIDE_TOOL_WINDOW_VIEW_HPP
#define AIDE_TOOL_WINDOW_VIEW_HPP

#include <optional>

#include <aide/hierarchicalid.hpp>
#include <aide/menucontainerinterface.hpp>
#include <aide/toolwindowdescriptor.hpp>

#include "toolwindowappearance.hpp"

class QAction;
class QWidget;

namespace aide::core
{
    /// One of the six places a Tool Window can live.
    struct ToolWindowPlace
    {
        ToolWindowAnchor anchor{ToolWindowAnchor::Left};
        ToolWindowSplit split{ToolWindowSplit::Primary};

        bool operator==(const ToolWindowPlace& rhs) const = default;
    };

    /**
     * @brief What the Tool Window view reports back to the Tool Window
     * Manager: things the user did.
     */
    class ToolWindowViewListener
    {
    public:
        ToolWindowViewListener()                              = default;
        virtual ~ToolWindowViewListener()                     = default;
        ToolWindowViewListener(const ToolWindowViewListener&) = delete;
        ToolWindowViewListener& operator=(const ToolWindowViewListener&) =
            delete;
        ToolWindowViewListener(ToolWindowViewListener&&)            = delete;
        ToolWindowViewListener& operator=(ToolWindowViewListener&&) = delete;

        /// The user asked to hide @p id (its title bar's hide button).
        virtual void onUserHidesToolWindow(const HierarchicalId& id) = 0;

        /// The user clicked the Tool Window Bar button of @p id.
        virtual void onUserTogglesToolWindow(const HierarchicalId& id) = 0;

        /// The user dropped @p id at @p place (dragging its title bar) or
        /// picked @p place in the options menu's Move To.
        virtual void onUserMovesToolWindow(const HierarchicalId& id,
                                           ToolWindowPlace place) = 0;

        /// Keyboard focus moved into @p id.
        virtual void onToolWindowFocused(const HierarchicalId& id) = 0;

        /// The user picked Help in the options menu.
        virtual void onUserWantsHelp(const HierarchicalId& id) = 0;

        /// The user picked Remove from Sidebar in the options menu.
        virtual void onUserRemovesFromBar(const HierarchicalId& id) = 0;

        /// The user picked @p mode in the options menu's View Mode.
        virtual void onUserChangesViewMode(const HierarchicalId& id,
                                           ToolWindowViewMode mode) = 0;
    };

    /**
     * @brief How the Tool Window Manager presents Tool Windows; implemented
     * by the docking adapter in gui/toolwindows/, the only code that talks to
     * ADS (ADR 0003).
     *
     * The view only renders: the manager decides which Tool Window is shown
     * where, and the view reports user actions through the listener.
     */
    class ToolWindowView
    {
    public:
        ToolWindowView()                                 = default;
        virtual ~ToolWindowView()                        = default;
        ToolWindowView(const ToolWindowView&)            = delete;
        ToolWindowView& operator=(const ToolWindowView&) = delete;
        ToolWindowView(ToolWindowView&&)                 = delete;
        ToolWindowView& operator=(ToolWindowView&&)      = delete;

        /// @p listener may be null, which disconnects the current one.
        virtual void setListener(ToolWindowViewListener* listener) = 0;

        /**
         * @brief Adds a hidden Tool Window without content.
         *
         * @p activateAction is the window's activate action. The view makes
         * its shortcut work in the main window and shows it in tooltips; it
         * doesn't take ownership.
         */
        virtual void addToolWindow(const ToolWindowDescriptor& descriptor,
                                   QAction* activateAction) = 0;

        /// Puts @p content into the Tool Window, taking ownership of it.
        virtual void setContent(const HierarchicalId& id, QWidget* content) = 0;

        /// Removes the Tool Window and destroys its content.
        virtual void removeToolWindow(const HierarchicalId& id) = 0;

        /**
         * @brief Tells the view where a Tool Window lives while it is
         * hidden, so its Tool Window Bar button sits at @p place.
         *
         * A newly added Tool Window lives at its descriptor's default place.
         */
        virtual void setToolWindowPlace(const HierarchicalId& id,
                                        ToolWindowPlace place) = 0;

        /**
         * @brief Puts the Tool Window Bar button of @p id on its bar, or
         * takes it off and lists the Tool Window in the More Tool Windows
         * button instead. A newly added Tool Window is on its bar.
         */
        virtual void setToolWindowOnBar(const HierarchicalId& id,
                                        bool onBar) = 0;

        /**
         * @brief Presents the Tool Window in @p mode from now on: a shown
         * one at once, a hidden one when it is shown next. A newly added
         * Tool Window is Dock Pinned.
         *
         * A Dock Unpinned Tool Window that loses the keyboard focus is
         * reported to the listener as hidden by the user.
         */
        virtual void setViewMode(const HierarchicalId& id,
                                 ToolWindowViewMode mode) = 0;

        /// Shows the Tool Window at @p place, moving it there if needed.
        virtual void showToolWindow(const HierarchicalId& id,
                                    ToolWindowPlace place) = 0;

        virtual void hideToolWindow(const HierarchicalId& id) = 0;

        /// Moves keyboard focus into a shown Tool Window.
        virtual void focusToolWindow(const HierarchicalId& id) = 0;

        [[nodiscard]] virtual bool hasFocus(const HierarchicalId& id) const = 0;

        /**
         * @brief Adds a client title action to the title bar, before the
         * options button, taking ownership of it.
         */
        virtual void addTitleAction(const HierarchicalId& id,
                                    QAction* action) = 0;

        /// The client's part of the Tool Window's options menu.
        [[nodiscard]] virtual MenuContainerInterface* optionsMenu(
            const HierarchicalId& id) = 0;

        /// Offers Help in the Tool Window's options menu.
        virtual void enableHelp(const HierarchicalId& id) = 0;

        /**
         * @brief The Window menu's Hide Active Tool Window action: every
         * title bar's hide button names its current shortcut in its tooltip.
         *
         * @p action may be null. The view doesn't take ownership.
         */
        virtual void setHideActiveToolWindowAction(QAction* action) = 0;

        /**
         * @brief The size of the Tool Window's place (width at Left and
         * Right, height at Bottom): its current one while shown, otherwise
         * the last one it had or the one it is to get. Nothing if unknown.
         */
        [[nodiscard]] virtual std::optional<int> toolWindowSize(
            const HierarchicalId& id) const = 0;

        /**
         * @brief Applies the look of the Tool Window Bars and the layout of
         * the six places, also to the Tool Windows shown right now.
         */
        virtual void setAppearance(const ToolWindowAppearance& appearance) = 0;
    };
} // namespace aide::core

#endif // AIDE_TOOL_WINDOW_VIEW_HPP
