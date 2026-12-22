#ifndef AIDE_TOOL_WINDOW_MANAGER_INTERFACE_HPP
#define AIDE_TOOL_WINDOW_MANAGER_INTERFACE_HPP

#include <functional>
#include <optional>
#include <vector>

#include <QObject>
#include <QString>
#include <QStringList>

#include <aide/aidecore_export.h>
#include <aide/hierarchicalid.hpp>
#include <aide/menucontainerinterface.hpp>
#include <aide/toolwindowdescriptor.hpp>

class QAction;
class QWidget;

namespace aide
{
    /**
     * @brief Creates a Tool Window's content. Called once, the first time
     * the Tool Window is shown; the Tool Window Manager owns the result.
     */
    using ToolWindowFactory = std::function<QWidget*()>;

    /**
     * @brief The Tool Window Manager: registers Tool Windows and knows where
     * each one is placed and whether it is shown.
     *
     * Reached through Application::toolWindowManager(). Tool Windows need
     * ApplicationConfig::Feature::ToolWindows; without it every registration
     * is refused.
     *
     * Each Tool Window lives at one of six places, an Anchor combined with a
     * Split, and only one Tool Window per place is visible at a time:
     * showing another one hides the current one.
     *
     * Every function taking a Tool Window ID ignores IDs that are not
     * registered (queries then return false or an empty optional).
     */
    class AIDECORE_EXPORT ToolWindowManagerInterface : public QObject
    {
        Q_OBJECT
    public:
        ToolWindowManagerInterface() = default;
        ~ToolWindowManagerInterface() override;

        ToolWindowManagerInterface(const ToolWindowManagerInterface&) = delete;
        ToolWindowManagerInterface& operator=(
            const ToolWindowManagerInterface&)                   = delete;
        ToolWindowManagerInterface(ToolWindowManagerInterface&&) = delete;
        ToolWindowManagerInterface& operator=(ToolWindowManagerInterface&&) =
            delete;

        /**
         * @brief Registers a Tool Window whose content @p factory creates
         * the first time the window is shown.
         *
         * Also registers the window's activate action (see activate()) in
         * the ActionRegistry, with the descriptor's default shortcut, so it
         * appears in the Keymap. If the ID was registered before in this
         * session, its last Anchor, Split and visibility are restored
         * instead of the descriptor's defaults.
         *
         * @return false, registering nothing, when Tool Windows are off, the
         *         ID is already registered or @p factory is empty.
         */
        virtual bool registerToolWindow(const ToolWindowDescriptor& descriptor,
                                        ToolWindowFactory factory) = 0;

        /**
         * @brief Registers a Tool Window with finished @p content, taking
         * ownership of it; see the factory overload.
         *
         * @return false when the registration is refused; @p content is then
         *         deleted.
         */
        virtual bool registerToolWindow(const ToolWindowDescriptor& descriptor,
                                        QWidget* content) = 0;

        /**
         * @brief Removes a Tool Window and its activate action, and destroys
         * its content.
         *
         * Its Anchor, Split and visibility are remembered for the rest of
         * the session, so registering the same ID again restores them.
         * @return false when @p id is not registered.
         */
        virtual bool unregisterToolWindow(const HierarchicalId& id) = 0;

        [[nodiscard]] virtual bool isRegistered(
            const HierarchicalId& id) const = 0;

        /// The registered Tool Window IDs, in registration order.
        [[nodiscard]] virtual std::vector<HierarchicalId> toolWindows()
            const = 0;

        /**
         * @brief What the activate action and its shortcut do: shows and
         * focuses a hidden Tool Window, focuses a visible one without focus,
         * and hides a focused one.
         */
        virtual void activate(const HierarchicalId& id) = 0;

        /// Shows a Tool Window without focusing it.
        virtual void show(const HierarchicalId& id) = 0;

        virtual void hide(const HierarchicalId& id) = 0;

        [[nodiscard]] virtual bool isVisible(
            const HierarchicalId& id) const = 0;

        /**
         * @brief The Active Tool Window: the visible Tool Window that has
         * keyboard focus, or last had it. Empty when there is none, which
         * includes after the Active Tool Window was hidden.
         */
        [[nodiscard]] virtual std::optional<HierarchicalId> activeToolWindow()
            const = 0;

        [[nodiscard]] virtual std::optional<ToolWindowAnchor> anchor(
            const HierarchicalId& id) const = 0;

        [[nodiscard]] virtual std::optional<ToolWindowSplit> split(
            const HierarchicalId& id) const = 0;

        /// The place of Tool Window @p id: its Anchor and Split together.
        /// Empty when @p id is not registered.
        [[nodiscard]] virtual std::optional<ToolWindowPlace> place(
            const HierarchicalId& id) const = 0;

        /**
         * @brief Whether the user removed Tool Window @p id from its Tool
         * Window Bar ("Remove from Sidebar" in its options menu).
         *
         * A removed Tool Window has no bar button and is listed by the More
         * Tool Windows button instead. Activating it (see activate()) puts
         * it back on the bar of its Anchor, in its Split. The removed state
         * is saved with the arrangement.
         */
        [[nodiscard]] virtual bool isRemovedFromBar(
            const HierarchicalId& id) const = 0;

        /**
         * @brief The View Mode of Tool Window @p id; DockPinned unless the
         * user or setViewMode() changed it. The View Mode is saved with the
         * arrangement.
         */
        [[nodiscard]] virtual std::optional<ToolWindowViewMode> viewMode(
            const HierarchicalId& id) const = 0;

        /**
         * @brief Changes the View Mode of Tool Window @p id, as the View Mode
         * submenus of its options menu and of Window ▸ Active Tool Window do.
         *
         * A visible Tool Window is presented the new way at once and keeps
         * the keyboard focus if it had it; a hidden one stays hidden and
         * gets the new View Mode the next time it is shown.
         */
        virtual void setViewMode(const HierarchicalId& id,
                                 ToolWindowViewMode mode) = 0;

        /**
         * @brief Moves a Tool Window to the place @p anchor and @p split.
         *
         * A visible Tool Window stays visible and hides the one visible at
         * its new place; a hidden one stays hidden and shows there next
         * time. This is what the options menu's Move To does.
         */
        virtual void moveTo(const HierarchicalId& id, ToolWindowAnchor anchor,
                            ToolWindowSplit split) = 0;

        /// Moves a Tool Window to @p place; see the overload above.
        virtual void moveTo(const HierarchicalId& id,
                            ToolWindowPlace place) = 0;

        /**
         * @brief Adds @p action as a button to the title bar of Tool Window
         * @p id, after the title actions added before and before the
         * options button ("⋮").
         *
         * The button shows the action's icon (its text when it has none)
         * and its tooltip. The Tool Window takes ownership of @p action and
         * destroys it when it is unregistered.
         *
         * @return false when @p id is not registered; @p action is then
         *         deleted.
         */
        virtual bool addTitleAction(const HierarchicalId& id,
                                    QAction* action) = 0;

        /**
         * @brief The client's part of the options menu of Tool Window @p id:
         * the menu the "⋮" button and a right-click on the title bar open.
         *
         * Entries added to its menu() come first in the options menu, above
         * a separator and aIDE's own entries. The container belongs to the
         * Tool Window and lives until it is unregistered.
         *
         * @return nullptr when @p id is not registered.
         */
        [[nodiscard]] virtual MenuContainerInterface* optionsMenu(
            const HierarchicalId& id) = 0;

        /**
         * @name Tool Window Layouts
         *
         * A Tool Window Layout is a named, saved arrangement of all Tool
         * Windows: their Anchors, Splits, visibility, removed state and
         * sizes, including those of Tool Window IDs that are not registered
         * right now. Layouts are saved in the settings right away and
         * survive a restart. The Window menu's Layouts submenu offers the
         * same operations.
         *
         * Layout names are trimmed; an empty name or one that another
         * layout already has is refused.
         */
        ///@{

        /// The names of the saved layouts, in the order they were saved.
        [[nodiscard]] virtual QStringList layouts() const = 0;

        /**
         * @brief Saves the current arrangement as a new layout ("Save
         * Current Layout as New…").
         *
         * Later changes to the arrangement don't change the layout.
         * @return false when the name is refused.
         */
        virtual bool saveLayoutAs(const QString& name) = 0;

        /**
         * @brief Arranges every Tool Window as layout @p name says; Tool
         * Windows the layout doesn't know get their registration defaults.
         * @return false when there is no layout @p name.
         */
        virtual bool applyLayout(const QString& name) = 0;

        /// Arranges every Tool Window as its registration defaults say.
        virtual void applyDefaultLayout() = 0;

        /**
         * @brief The name of the layout applied last, if that was a saved
         * one; empty after applyDefaultLayout() and before any layout was
         * applied.
         */
        [[nodiscard]] virtual std::optional<QString> appliedLayout() const = 0;

        /// Whether the layout applied last was the Default one.
        [[nodiscard]] virtual bool isDefaultLayoutApplied() const = 0;

        /// @return false when there is no layout @p name or @p newName is
        ///         refused.
        virtual bool renameLayout(const QString& name,
                                  const QString& newName) = 0;

        /// @return false when there is no layout @p name.
        virtual bool deleteLayout(const QString& name) = 0;
        ///@}

    signals:
        /// A Tool Window became visible, by the user or from code.
        void toolWindowShown(const aide::HierarchicalId& id);

        /// A Tool Window was hidden, by the user or from code.
        void toolWindowHidden(const aide::HierarchicalId& id);

        /// activeToolWindow() changed.
        void activeToolWindowChanged();

        /// A Tool Window's Anchor or Split changed, by the user or from code.
        void toolWindowMoved(const aide::HierarchicalId& id);

        /// A Tool Window's View Mode changed, by the user or from code.
        void toolWindowViewModeChanged(const aide::HierarchicalId& id);

        /// A layout was saved, renamed or deleted: layouts() changed.
        void layoutsChanged();
    };
} // namespace aide

#endif // AIDE_TOOL_WINDOW_MANAGER_INTERFACE_HPP
