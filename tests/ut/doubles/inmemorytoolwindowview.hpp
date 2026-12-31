#ifndef AIDE_IN_MEMORY_TOOL_WINDOW_VIEW_HPP
#define AIDE_IN_MEMORY_TOOL_WINDOW_VIEW_HPP

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <QAction>
#include <QWidget>

#include <aide/hierarchicalid.hpp>
#include <aide/toolwindowdescriptor.hpp>

#include "actions/menucontainer.hpp"
#include "toolwindows/toolwindowview.hpp"

namespace aide::test
{
    /**
     * @brief A ToolWindowView without widgets or ADS: it remembers what the
     * Tool Window Manager presents, so the manager's rules can be tested
     * without an aide::Application.
     *
     * The user...() functions do what a user does in the real view and report
     * it to the listener the same way. Focus is modelled as far as the
     * ToolWindowView contract describes it: at most one Tool Window has it,
     * hiding or re-placing that one takes it away, and a Dock Unpinned one
     * that loses it is reported as hidden by the user. How ADS lays out,
     * sizes and focuses real widgets is covered by the [Application] tests.
     */
    class InMemoryToolWindowView : public core::ToolWindowView
    {
    public:
        InMemoryToolWindowView();
        ~InMemoryToolWindowView() override;
        InMemoryToolWindowView(const InMemoryToolWindowView&) = delete;
        InMemoryToolWindowView& operator=(const InMemoryToolWindowView&) =
            delete;
        InMemoryToolWindowView(InMemoryToolWindowView&&)            = delete;
        InMemoryToolWindowView& operator=(InMemoryToolWindowView&&) = delete;

        void setListener(core::ToolWindowViewListener* listener) override;
        void addToolWindow(const ToolWindowDescriptor& descriptor,
                           QAction* activateAction) override;
        void setContent(const HierarchicalId& id, QWidget* content) override;
        void removeToolWindow(const HierarchicalId& id) override;
        void setToolWindowPlace(const HierarchicalId& id,
                                ToolWindowPlace place) override;
        void setToolWindowOnBar(const HierarchicalId& id, bool onBar) override;
        void setViewMode(const HierarchicalId& id,
                         ToolWindowViewMode mode) override;
        void showToolWindow(const HierarchicalId& id,
                            ToolWindowPlace place) override;
        void hideToolWindow(const HierarchicalId& id) override;
        void focusToolWindow(const HierarchicalId& id) override;
        void setActiveToolWindow(
            const std::optional<HierarchicalId>& id) override;
        [[nodiscard]] bool hasFocus(const HierarchicalId& id) const override;
        void addTitleAction(const HierarchicalId& id, QAction* action) override;
        [[nodiscard]] MenuContainerInterface* optionsMenu(
            const HierarchicalId& id) override;
        void setHelpEnabled(const HierarchicalId& id, bool enabled) override;
        void setCommandActions(
            const core::ToolWindowCommandActions& actions) override;
        [[nodiscard]] std::optional<int> toolWindowSize(
            const HierarchicalId& id) const override;
        void setToolWindowSize(const HierarchicalId& id,
                               std::optional<int> size) override;
        void setAppearance(
            const core::ToolWindowAppearance& appearance) override;
        void stretchToolWindow(const HierarchicalId& id,
                               core::ToolWindowStretch direction) override;
        void toggleMaximized(const HierarchicalId& id) override;

        // --- What the user does ------------------------------------------

        void userClicksBarButton(const HierarchicalId& id) const;
        void userDropsAt(const HierarchicalId& id, ToolWindowPlace place) const;
        void userRemovesFromBar(const HierarchicalId& id) const;
        /// Picks @p direction in the options menu's Resize.
        void userStretches(const HierarchicalId& id,
                           core::ToolWindowStretch direction) const;
        /// Drags the edge of the shown @p id until it has the size @p size.
        void userResizes(const HierarchicalId& id, int size);
        void userFocuses(const HierarchicalId& id);
        void userFocusesCentralArea();

        // --- What the view presents --------------------------------------

        [[nodiscard]] bool isShown(const HierarchicalId& id) const;
        [[nodiscard]] ToolWindowPlace placeOf(const HierarchicalId& id) const;
        [[nodiscard]] bool isOnBar(const HierarchicalId& id) const;
        [[nodiscard]] ToolWindowViewMode viewModeOf(
            const HierarchicalId& id) const;
        [[nodiscard]] QWidget* contentOf(const HierarchicalId& id) const;
        [[nodiscard]] bool offersHelp(const HierarchicalId& id) const;
        [[nodiscard]] bool isMaximized(const HierarchicalId& id) const;
        /// The directions @p id was stretched in, oldest first.
        [[nodiscard]] std::vector<core::ToolWindowStretch> stretchesOf(
            const HierarchicalId& id) const;
        /// Whether the bar button of @p id has the active highlight.
        [[nodiscard]] bool isHighlighted(const HierarchicalId& id) const;
        [[nodiscard]] const core::ToolWindowCommandActions& commandActions()
            const;

    private:
        struct Window
        {
            explicit Window(const ToolWindowDescriptor& descriptor);

            /// Only a shown Dock Pinned one can be maximized and stretched.
            [[nodiscard]] bool isDocked() const;

            HierarchicalId id;
            ToolWindowPlace place;
            std::optional<int> size;
            ToolWindowViewMode viewMode{ToolWindowViewMode::DockPinned};
            bool shown{false};
            bool onBar{true};
            bool help{false};
            std::unique_ptr<QWidget> content;
            std::vector<std::unique_ptr<QAction>> titleActions;
            std::unique_ptr<MenuContainer> options;
            std::vector<core::ToolWindowStretch> stretches;
        };

        [[nodiscard]] Window* find(const HierarchicalId& id);
        [[nodiscard]] const Window& window(const HierarchicalId& id) const;
        void present(Window& window, ToolWindowPlace place);
        void moveFocus(const std::optional<std::string>& target);
        void loseFocus(const std::string& name);
        void clearMaximized(const std::string& name);

        core::ToolWindowViewListener* m_listener{nullptr};
        std::map<std::string, Window> m_windows;
        core::ToolWindowCommandActions m_commandActions;
        // Names of the Tool Windows; none if the central area has the focus.
        std::optional<std::string> m_focused;
        std::optional<std::string> m_highlighted;
        std::optional<std::string> m_maximized;
    };
} // namespace aide::test

#endif // AIDE_IN_MEMORY_TOOL_WINDOW_VIEW_HPP
