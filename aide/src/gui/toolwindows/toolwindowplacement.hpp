#ifndef AIDE_TOOL_WINDOW_PLACEMENT_HPP
#define AIDE_TOOL_WINDOW_PLACEMENT_HPP

#include <map>
#include <string>

#include "toolwindowentry.hpp"
#include "toolwindows/toolwindowappearance.hpp"
#include "toolwindows/toolwindowview.hpp"

class QMainWindow;

namespace ads
{
    class CDockAreaWidget;
    class CDockManager;
} // namespace ads

namespace aide::gui
{
    /**
     * @brief Where Tool Windows go in ADS: puts a dock widget at its place
     * the way its View Mode asks for, and takes it out again.
     *
     * Dock Pinned Tool Windows at one place share a dock area. A new area
     * goes next to the area of the same Anchor's other Split, else next to
     * the central area or along the whole container, as the appearance says.
     * Dock Unpinned ones become auto-hide overlays, Float and Window ones
     * floating windows.
     */
    // cppcheck-suppress noConstructor
    class ToolWindowPlacement
    {
    public:
        using Entries = std::map<std::string, ToolWindowEntry>;

        /// All of them must outlive the placement; @p entries are the Tool
        /// Windows whose dock areas a new one can join.
        ToolWindowPlacement(const QMainWindow& mainWindow,
                            ads::CDockManager& dockManager,
                            const Entries& entries);

        /// The layout for the Tool Windows placed from now on.
        void setAppearance(const core::ToolWindowAppearance& appearance);

        /// Puts @p entry, which must not be placed, at @p place in its View
        /// Mode. It isn't shown yet.
        void place(ToolWindowEntry& entry, core::ToolWindowPlace place);
        /// Takes a placed dock widget out of the dock manager; it has no
        /// parent afterwards.
        void remove(ads::CDockWidget& dockWidget);
        /// Hides ADS's own side bars, which every new overlay brings back.
        void hideAutoHideSideBars() const;

    private:
        [[nodiscard]] ads::CDockAreaWidget* areaAt(
            core::ToolWindowPlace place, const ToolWindowEntry& except) const;
        void placeUnpinned(ToolWindowEntry& entry, core::ToolWindowPlace place);
        void placeFloating(ToolWindowEntry& entry);

        const QMainWindow& m_mainWindow;
        ads::CDockManager& m_dockManager;
        const Entries& m_entries;
        core::ToolWindowAppearance m_appearance;
    };
} // namespace aide::gui

#endif // AIDE_TOOL_WINDOW_PLACEMENT_HPP
