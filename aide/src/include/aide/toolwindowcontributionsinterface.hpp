#ifndef AIDE_TOOL_WINDOW_CONTRIBUTIONS_INTERFACE_HPP
#define AIDE_TOOL_WINDOW_CONTRIBUTIONS_INTERFACE_HPP

#include <functional>

#include <aide/hierarchicalid.hpp>
#include <aide/toolwindowdescriptor.hpp>

class QAction;
class QWidget;

namespace aide
{
    class MenuContainerInterface;

    /**
     * @brief Creates a Tool Window's content. Called once, the first time
     * the Tool Window is shown; the Tool Window Manager owns the result.
     */
    using ToolWindowFactory = std::function<QWidget*()>;

    /**
     * @brief Adds Tool Windows and shows and hides them: the part of the
     * ToolWindowManagerInterface that is open to Plugins too.
     *
     * Every function taking a Tool Window ID ignores IDs that are not
     * registered (queries then return false).
     */
    class ToolWindowContributionsInterface
    {
    public:
        virtual ~ToolWindowContributionsInterface() = default;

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
    };
} // namespace aide

#endif // AIDE_TOOL_WINDOW_CONTRIBUTIONS_INTERFACE_HPP
