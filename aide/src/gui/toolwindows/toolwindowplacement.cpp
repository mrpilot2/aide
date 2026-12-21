#include "toolwindowplacement.hpp"

#include <AutoHideDockContainer.h>
#include <AutoHideSideBar.h>
#include <DockAreaWidget.h>
#include <DockManager.h>
#include <DockWidget.h>
#include <FloatingDockContainer.h>

#include <QMainWindow>
#include <QPoint>
#include <QSize>

#include "toolwindowstyle.hpp"

using aide::ToolWindowAnchor;
using aide::ToolWindowSplit;
using aide::core::ToolWindowPlace;
using aide::gui::ToolWindowEntry;
using aide::gui::ToolWindowPlacement;

namespace
{
    // The width or height of a Dock Unpinned Tool Window without a size.
    constexpr int defaultUnpinnedSize{300};
    // The smallest size a floating Tool Window opens with.
    constexpr QSize minimumFloatingSize{400, 300};

    ads::SideBarLocation sideBarOf(ToolWindowAnchor anchor)
    {
        switch (anchor) {
        case ToolWindowAnchor::Left:
            return ads::SideBarLeft;
        case ToolWindowAnchor::Right:
            return ads::SideBarRight;
        case ToolWindowAnchor::Bottom:
            return ads::SideBarBottom;
        }
        return ads::SideBarLeft;
    }

    bool isSideBySide(ToolWindowAnchor anchor,
                      const aide::core::ToolWindowAppearance& appearance)
    {
        switch (anchor) {
        case ToolWindowAnchor::Left:
            return appearance.sideBySideLeft;
        case ToolWindowAnchor::Right:
            return appearance.sideBySideRight;
        case ToolWindowAnchor::Bottom:
            break;
        }
        return false;
    }

    // Where a place's dock area goes relative to the area of its Anchor's
    // other Split: Primary is above Secondary at Left and Right, and left of
    // it at Bottom. Side by side, Primary is the one at the edge.
    ads::DockWidgetArea sideOfSibling(
        ToolWindowPlace place,
        const aide::core::ToolWindowAppearance& appearance)
    {
        const bool primary = place.split == ToolWindowSplit::Primary;
        if (place.anchor == ToolWindowAnchor::Bottom) {
            return primary ? ads::LeftDockWidgetArea : ads::RightDockWidgetArea;
        }
        if (isSideBySide(place.anchor, appearance)) {
            const bool towardsLeft =
                primary == (place.anchor == ToolWindowAnchor::Left);
            return towardsLeft ? ads::LeftDockWidgetArea
                               : ads::RightDockWidgetArea;
        }
        return primary ? ads::TopDockWidgetArea : ads::BottomDockWidgetArea;
    }
} // namespace

ToolWindowPlacement::ToolWindowPlacement(const QMainWindow& mainWindow,
                                         ads::CDockManager& dockManager,
                                         const Entries& entries)
    : m_mainWindow{mainWindow}
    , m_dockManager{dockManager}
    , m_entries{entries}
{}

void ToolWindowPlacement::setAppearance(
    const core::ToolWindowAppearance& appearance)
{
    m_appearance = appearance;
}

void ToolWindowPlacement::place(ToolWindowEntry& entry, ToolWindowPlace place)
{
    auto* dockWidget = entry.dockWidget.data();
    entry.place      = place;
    entry.placedMode = entry.viewMode;
    if (entry.viewMode == ToolWindowViewMode::DockUnpinned) {
        placeUnpinned(entry, place);
        return;
    }
    if (isFloating(entry.viewMode)) {
        placeFloating(entry);
        return;
    }

    if (auto* area = areaAt(place, entry); area != nullptr) {
        m_dockManager.addDockWidgetTabToArea(dockWidget, area);
        return;
    }

    const auto otherSplit = place.split == ToolWindowSplit::Primary
                                ? ToolWindowSplit::Secondary
                                : ToolWindowSplit::Primary;
    if (auto* sibling =
            areaAt(ToolWindowPlace{.anchor = place.anchor, .split = otherSplit},
                   entry);
        sibling != nullptr) {
        m_dockManager.addDockWidget(sideOfSibling(place, m_appearance),
                                    dockWidget, sibling);
        return;
    }

    // Next to the central area, or along the whole container: the sides
    // in the widescreen layout, so they span the full height, otherwise
    // Bottom, so it spans the full width.
    auto* central = m_dockManager.centralWidget() != nullptr
                        ? m_dockManager.centralWidget()->dockAreaWidget()
                        : nullptr;
    const bool alongContainer =
        (place.anchor == ToolWindowAnchor::Bottom) != m_appearance.widescreen;
    auto* target = alongContainer ? nullptr : central;
    switch (place.anchor) {
    case ToolWindowAnchor::Left:
        m_dockManager.addDockWidget(ads::LeftDockWidgetArea, dockWidget,
                                    target);
        break;
    case ToolWindowAnchor::Right:
        m_dockManager.addDockWidget(ads::RightDockWidgetArea, dockWidget,
                                    target);
        break;
    case ToolWindowAnchor::Bottom:
        m_dockManager.addDockWidget(ads::BottomDockWidgetArea, dockWidget,
                                    target);
        break;
    }
}

void ToolWindowPlacement::remove(ads::CDockWidget& dockWidget)
{
    // ADS lets go of an auto-hide dock widget only after docking it again.
    if (dockWidget.isAutoHide()) { dockWidget.setAutoHide(false); }
    m_dockManager.removeDockWidget(&dockWidget);
    // Its dock area, overlay or floating window may be deleted; the view
    // deletes a parentless dock widget that is never placed again.
    dockWidget.setParent(nullptr);
}

ads::CDockAreaWidget* ToolWindowPlacement::areaAt(
    ToolWindowPlace place, const ToolWindowEntry& except) const
{
    for (const auto& [name, other] : m_entries) {
        if (&other == &except || other.place != place ||
            other.placedMode != ToolWindowViewMode::DockPinned ||
            other.dockWidget == nullptr) {
            continue;
        }
        if (auto* area = other.dockWidget->dockAreaWidget(); area != nullptr) {
            return area;
        }
    }
    return nullptr;
}

void ToolWindowPlacement::placeUnpinned(ToolWindowEntry& entry,
                                        ToolWindowPlace place)
{
    auto* container = m_dockManager.addAutoHideDockWidget(
        sideBarOf(place.anchor), entry.dockWidget);
    if (container != nullptr) {
        container->setSize(entry.size.pending.value_or(
            entry.size.last.value_or(defaultUnpinnedSize)));
    }
    entry.size.pending.reset();
    hideAutoHideSideBars();
}

void ToolWindowPlacement::placeFloating(ToolWindowEntry& entry)
{
    auto* floating = m_dockManager.addDockWidgetFloating(entry.dockWidget);
    if (floating == nullptr) { return; }
    // A Window is an ordinary top-level window; a floating window parented
    // to the dock manager stays above the main window.
    if (entry.viewMode == ToolWindowViewMode::Window) {
        floating->setParent(nullptr, floating->windowFlags());
    }
    // Closing the main window quits, whatever Tool Window floats.
    floating->setAttribute(Qt::WA_QuitOnClose, false);
    // A Window has no parent to inherit the title bar style from.
    if (!floating->styleSheet().contains(toolWindowTitleBarStyleSheet())) {
        floating->setStyleSheet(floating->styleSheet() +
                                toolWindowTitleBarStyleSheet());
    }

    const auto size =
        entry.dockWidget->sizeHint().expandedTo(minimumFloatingSize);
    floating->resize(size);
    floating->move(m_mainWindow.geometry().center() -
                   QPoint{size.width() / 2, size.height() / 2});
    entry.size.pending.reset();
}

void ToolWindowPlacement::hideAutoHideSideBars() const
{
    // The Tool Window Bars show the buttons. ADS's side bars show
    // themselves with every tab, so they never get any room.
    for (const auto location : {ads::SideBarLeft, ads::SideBarRight,
                                ads::SideBarBottom, ads::SideBarTop}) {
        if (auto* bar = m_dockManager.autoHideSideBar(location);
            bar != nullptr) {
            bar->setMaximumSize(0, 0);
            bar->hide();
        }
    }
}
