#ifndef AIDE_TOOL_WINDOW_MODEL_HPP
#define AIDE_TOOL_WINDOW_MODEL_HPP

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "toolwindowview.hpp"

namespace aide::core
{
    /**
     * @brief The state and rules of Tool Windows, without widgets or ADS.
     *
     * Tool Windows are keyed by their Tool Window ID's name(), so state
     * remembered for an unregistered ID doesn't depend on the lifetime of
     * that ID's level strings. The model enforces one visible Tool Window
     * per place and tracks the Active Tool Window; the Tool Window Manager
     * mirrors its decisions to the view and emits the signals.
     */
    class ToolWindowModel
    {
    public:
        /// Where a Tool Window is, whether it is shown, and its size.
        struct State
        {
            ToolWindowPlace place;
            bool visible{false};
            /// The last known size (width at Left and Right, height at
            /// Bottom); the manager refreshes it from the view.
            std::optional<int> size;
            /// Removed from its Tool Window Bar by the user.
            bool removedFromBar{false};
            ToolWindowViewMode viewMode{ToolWindowViewMode::DockPinned};
        };

        /**
         * @brief Adds a hidden Tool Window.
         * @return the state it should get: the one remembered from an
         *         earlier registration of @p id, otherwise @p defaults.
         *         Call show() to apply a visible state.
         */
        State add(const std::string& id, State defaults);

        /// Removes @p id and remembers its state for a later add().
        void remove(const std::string& id);

        [[nodiscard]] bool contains(const std::string& id) const;

        /**
         * @brief Remembers @p state for a later add() of @p id, as if @p id
         * had been removed with it. Ignored while @p id is registered.
         */
        void remember(const std::string& id, State state);

        /// Forgets the state remembered for unregistered @p id.
        void forget(const std::string& id);

        /// The state of every known ID: registered and remembered ones.
        [[nodiscard]] std::map<std::string, State> knownStates() const;

        void setSize(const std::string& id, std::optional<int> size);

        void setRemovedFromBar(const std::string& id, bool removed);

        void setViewMode(const std::string& id, ToolWindowViewMode mode);

        /// Registered IDs in the order they were added.
        [[nodiscard]] const std::vector<std::string>& ids() const;

        [[nodiscard]] std::optional<State> state(const std::string& id) const;

        /// Moves @p id to @p place, leaving its visibility as it is.
        void setPlace(const std::string& id, ToolWindowPlace place);

        /**
         * @brief Marks @p id visible.
         * @return the visible Tool Windows at the same place, which are now
         *         hidden.
         */
        std::vector<std::string> show(const std::string& id);

        /**
         * @brief Marks @p id hidden; it stops being the Active Tool Window.
         * @return false if it was not visible.
         */
        bool hide(const std::string& id);

        [[nodiscard]] const std::optional<std::string>& active() const;

        /**
         * @brief Makes visible @p id the Active Tool Window.
         * @return whether the Active Tool Window changed.
         */
        bool setActive(const std::string& id);

    private:
        std::vector<std::string> m_order;
        std::map<std::string, State> m_states;
        std::map<std::string, State> m_remembered;
        std::optional<std::string> m_active;
    };
} // namespace aide::core

#endif // AIDE_TOOL_WINDOW_MODEL_HPP
