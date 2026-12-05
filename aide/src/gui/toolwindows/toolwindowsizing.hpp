#ifndef AIDE_TOOL_WINDOW_SIZING_HPP
#define AIDE_TOOL_WINDOW_SIZING_HPP

#include <array>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <QList>
#include <QPointer>
#include <QSplitter>

#include "toolwindowentry.hpp"

namespace aide::gui
{
    /**
     * @brief The sizes of docked Tool Windows: the size each keeps or its
     * Split shares, Resize (stretching an edge) and Maximize.
     *
     * Sizes are across the Anchor: the width at Left and Right, the height
     * at Bottom. They are applied by resizing the dock manager's splitters
     * around a Tool Window's dock area, the central side giving up or taking
     * the space.
     */
    class ToolWindowSizing
    {
    public:
        /// Whether each Tool Window keeps its own size (the default), or
        /// the Tool Windows of a Split share one.
        void setSizePerToolWindow(bool perToolWindow);

        /// The size @p entry has or will be shown at.
        [[nodiscard]] std::optional<int> sizeOf(
            const ToolWindowEntry& entry) const;
        /// Sets the size of @p entry; it is applied when the Tool Window is
        /// laid out next, see applyPendingSize().
        void setSize(ToolWindowEntry& entry, std::optional<int> size);
        /// Before showing @p entry at @p place: picks the size to show it at.
        void takeSizeToShow(ToolWindowEntry& entry,
                            core::ToolWindowPlace place) const;
        /// Before hiding @p entry: remembers the size it is shown at.
        void rememberShownSize(ToolWindowEntry& entry);

        /// Forgets the sizes of @p entry if moving it to @p place turns a
        /// width into a height or back.
        static void forgetSizeIfTurned(ToolWindowEntry& entry,
                                       core::ToolWindowPlace place);
        /// The size of the docked, visible @p entry; empty otherwise.
        [[nodiscard]] static std::optional<int> shownSize(
            const ToolWindowEntry& entry);
        /// Resizes the splitter around the docked @p entry to its pending
        /// size, if it has one.
        static void applyPendingSize(ToolWindowEntry& entry);
        /// Moves an edge of the docked, visible @p entry one step.
        static void stretch(ToolWindowEntry& entry,
                            core::ToolWindowStretch direction);

        /// The name of the maximized Tool Window, if one is.
        [[nodiscard]] std::optional<std::string> maximized() const;
        /// Lets the docked, visible @p entry take all the space around it.
        void maximize(ToolWindowEntry& entry);
        /// Gives the splitters back the sizes they had before @p name was
        /// maximized; does nothing unless @p name is maximized.
        void restoreMaximized(const std::string& name);
        /// Forgets that @p name is maximized, without restoring.
        void forgetMaximized(const std::string& name);

    private:
        // A maximized Tool Window: the splitter sizes it had before,
        // innermost splitter first, and its size then.
        struct Maximized
        {
            std::string name;
            std::vector<std::pair<QPointer<QSplitter>, QList<int>>> sizes;
            std::optional<int> size;
        };

        [[nodiscard]] std::optional<int>& splitSize(
            core::ToolWindowPlace place);
        [[nodiscard]] const std::optional<int>& splitSize(
            core::ToolWindowPlace place) const;

        bool m_perToolWindow{true};
        // The last size of each of the six places, shared by its Tool
        // Windows unless each keeps its own.
        static constexpr std::size_t PLACE_COUNT{6};
        std::array<std::optional<int>, PLACE_COUNT> m_splitSizes;
        std::optional<Maximized> m_maximized;
    };
} // namespace aide::gui

#endif // AIDE_TOOL_WINDOW_SIZING_HPP
