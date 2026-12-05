#include "toolwindowsizing.hpp"

#include <DockAreaWidget.h>
#include <DockWidget.h>
#include <algorithm>
#include <ranges>

using aide::ToolWindowAnchor;
using aide::ToolWindowSplit;
using aide::ToolWindowViewMode;
using aide::core::ToolWindowPlace;
using aide::core::ToolWindowStretch;
using aide::gui::ToolWindowEntry;
using aide::gui::ToolWindowSizing;

namespace
{
    // How far one Resize command moves an edge.
    constexpr int stretchStep{20};

    Qt::Orientation stretchOrientation(ToolWindowStretch direction)
    {
        return direction == ToolWindowStretch::Left ||
                       direction == ToolWindowStretch::Right
                   ? Qt::Horizontal
                   : Qt::Vertical;
    }

    // An index for each of the six places.
    std::size_t placeIndex(ToolWindowPlace place)
    {
        const auto anchor = static_cast<std::size_t>(place.anchor);
        return (2 * anchor) + (place.split == ToolWindowSplit::Primary ? 0 : 1);
    }

    Qt::Orientation sizeOrientation(ToolWindowAnchor anchor)
    {
        return anchor == ToolWindowAnchor::Bottom ? Qt::Vertical
                                                  : Qt::Horizontal;
    }

    // The neighbour that gives up or takes the space when a place is
    // resized: the central side of the splitter.
    int neighbourIndex(ToolWindowAnchor anchor, int index, int count)
    {
        const int towardsCenter =
            anchor == ToolWindowAnchor::Left ? index + 1 : index - 1;
        if (towardsCenter >= 0 && towardsCenter < count) {
            return towardsCenter;
        }
        return anchor == ToolWindowAnchor::Left ? index - 1 : index + 1;
    }

    // Only docked Tool Windows sit in the dock manager's splitters.
    bool isDockedAndVisible(const ToolWindowEntry& entry)
    {
        return entry.place.has_value() && entry.dockWidget != nullptr &&
               entry.placedMode == ToolWindowViewMode::DockPinned &&
               entry.dockWidget->isVisible();
    }
} // namespace

void ToolWindowSizing::setSizePerToolWindow(bool perToolWindow)
{
    m_perToolWindow = perToolWindow;
}

std::optional<int>& ToolWindowSizing::splitSize(ToolWindowPlace place)
{
    return m_splitSizes.at(placeIndex(place));
}

const std::optional<int>& ToolWindowSizing::splitSize(
    ToolWindowPlace place) const
{
    return m_splitSizes.at(placeIndex(place));
}

std::optional<int> ToolWindowSizing::sizeOf(const ToolWindowEntry& entry) const
{
    // Sharing its Split's size, a hidden Tool Window will show at that size,
    // not at a size of its own it was given earlier.
    if (!m_perToolWindow && !shownSize(entry)) {
        if (const auto& size = splitSize(entry.bar.place); size.has_value()) {
            return size;
        }
    }
    // A size not applied yet is the one the user will see.
    if (entry.size.pending.has_value()) { return entry.size.pending; }
    if (m_maximized.has_value() && m_maximized->name == entry.id.name()) {
        return m_maximized->size;
    }
    if (const auto size = shownSize(entry); size.has_value()) { return size; }
    return entry.size.last;
}

void ToolWindowSizing::setSize(ToolWindowEntry& entry, std::optional<int> size)
{
    // A size set from outside ends Maximize.
    restoreMaximized(entry.id.name());
    entry.size.pending = size;
    entry.size.last    = size;
    if (!m_perToolWindow) { splitSize(entry.bar.place) = size; }
}

void ToolWindowSizing::takeSizeToShow(ToolWindowEntry& entry,
                                      ToolWindowPlace place) const
{
    if (!m_perToolWindow) {
        // The Split's size, which the last Tool Window shown there left.
        if (const auto& size = splitSize(place); size.has_value()) {
            entry.size.pending = size;
        }
        return;
    }
    if (!entry.size.pending.has_value()) {
        entry.size.pending = entry.size.last;
    }
}

void ToolWindowSizing::rememberShownSize(ToolWindowEntry& entry)
{
    if (const auto size = shownSize(entry); size.has_value()) {
        entry.size.last = size;
        if (entry.place.has_value()) { splitSize(*entry.place) = size; }
    }
}

void ToolWindowSizing::forgetSizeIfTurned(ToolWindowEntry& entry,
                                          ToolWindowPlace place)
{
    // A width doesn't make a good height: a Tool Window moved between a side
    // and Bottom gets the size ADS gives it at its new place.
    if (sizeOrientation(entry.bar.place.anchor) !=
        sizeOrientation(place.anchor)) {
        entry.size.pending.reset();
        entry.size.last.reset();
    }
}

std::optional<int> ToolWindowSizing::shownSize(const ToolWindowEntry& entry)
{
    if (!entry.place.has_value() || entry.dockWidget == nullptr ||
        !entry.dockWidget->isVisible() || isFloating(entry.placedMode)) {
        return {};
    }
    // The dock area is what applyPendingSize() sizes in its splitter.
    const auto* area = entry.dockWidget->dockAreaWidget();
    if (area == nullptr) { return {}; }
    return sizeOrientation(entry.place->anchor) == Qt::Horizontal
               ? area->width()
               : area->height();
}

void ToolWindowSizing::applyPendingSize(ToolWindowEntry& entry)
{
    if (!entry.size.pending.has_value() || !entry.place.has_value() ||
        entry.dockWidget == nullptr ||
        entry.placedMode != ToolWindowViewMode::DockPinned) {
        return;
    }
    const auto anchor      = entry.place->anchor;
    const auto orientation = sizeOrientation(anchor);

    QWidget* child = entry.dockWidget->dockAreaWidget();
    while (child != nullptr) {
        auto* splitter = qobject_cast<QSplitter*>(child->parentWidget());
        if (splitter == nullptr) { return; }
        if (splitter->orientation() != orientation) {
            child = splitter;
            continue;
        }

        auto sizes      = splitter->sizes();
        const int index = splitter->indexOf(child);
        const int other =
            neighbourIndex(anchor, index, static_cast<int>(sizes.size()));
        if (index < 0 || other < 0 || other >= sizes.size()) { return; }

        const int wanted = *entry.size.pending;
        const int total  = sizes[index] + sizes[other];
        if (total <= wanted) { return; }
        sizes[other] = total - wanted;
        sizes[index] = wanted;
        splitter->setSizes(sizes);
        entry.size.pending.reset();
        return;
    }
}

void ToolWindowSizing::stretch(ToolWindowEntry& entry,
                               ToolWindowStretch direction)
{
    if (!entry.place.has_value() || !isDockedAndVisible(entry)) { return; }
    const auto anchor      = entry.place->anchor;
    const auto orientation = stretchOrientation(direction);
    // Across the Anchor the edge facing the central area may be in an outer
    // splitter; along it, the edge to the other Split is in the dock area's
    // own one.
    const bool acrossAnchor = orientation == sizeOrientation(anchor);

    QWidget* child = entry.dockWidget->dockAreaWidget();
    while (child != nullptr) {
        auto* splitter = qobject_cast<QSplitter*>(child->parentWidget());
        if (splitter == nullptr) { return; }
        if (splitter->orientation() != orientation) {
            if (!acrossAnchor) { return; }
            child = splitter;
            continue;
        }

        auto sizes      = splitter->sizes();
        const int index = splitter->indexOf(child);
        const int other =
            neighbourIndex(anchor, index, static_cast<int>(sizes.size()));
        if (index < 0 || other < 0 || other >= sizes.size() ||
            !splitter->widget(other)->isVisibleTo(splitter)) {
            return;
        }
        // Moving the edge towards the neighbour shrinks it.
        const bool towardsHigher = direction == ToolWindowStretch::Right ||
                                   direction == ToolWindowStretch::Bottom;
        const bool grows = towardsHigher == (other > index);
        const int step =
            std::min(stretchStep, grows ? sizes[other] - 1 : sizes[index] - 1);
        if (step <= 0) { return; }
        sizes[index] += grows ? step : -step;
        sizes[other] += grows ? -step : step;
        // The user's size wins over one still waiting to be applied.
        entry.size.pending.reset();
        splitter->setSizes(sizes);
        return;
    }
}

std::optional<std::string> ToolWindowSizing::maximized() const
{
    if (!m_maximized.has_value()) { return {}; }
    return m_maximized->name;
}

void ToolWindowSizing::maximize(ToolWindowEntry& entry)
{
    if (!isDockedAndVisible(entry)) { return; }

    Maximized maximized{.name  = entry.id.name(),
                        .sizes = {},
                        .size  = shownSize(entry)};
    // In every splitter up to the dock manager, the part holding the Tool
    // Window takes all the space; the others shrink to their minimum.
    QWidget* child = entry.dockWidget->dockAreaWidget();
    while (child != nullptr) {
        auto* splitter = qobject_cast<QSplitter*>(child->parentWidget());
        if (splitter == nullptr) { break; }
        auto sizes      = splitter->sizes();
        const int index = splitter->indexOf(child);
        if (index < 0) { break; }
        maximized.sizes.emplace_back(splitter, sizes);
        int total{0};
        for (qsizetype i = 0; i < sizes.size(); ++i) {
            if (!splitter->widget(static_cast<int>(i))->isVisibleTo(splitter)) {
                continue;
            }
            total += sizes[i];
            sizes[i] = 0;
        }
        sizes[index] = total;
        splitter->setSizes(sizes);
        child = splitter;
    }
    entry.size.pending.reset();
    m_maximized = std::move(maximized);
}

void ToolWindowSizing::restoreMaximized(const std::string& name)
{
    if (!m_maximized.has_value() || m_maximized->name != name) { return; }
    const auto maximized = std::move(*m_maximized);
    m_maximized.reset();
    // The outer splitters first, as they decide how much the inner get.
    for (const auto& [splitter, sizes] :
         std::ranges::reverse_view(maximized.sizes)) {
        if (splitter != nullptr && splitter->count() == sizes.size()) {
            splitter->setSizes(sizes);
        }
    }
}

void ToolWindowSizing::forgetMaximized(const std::string& name)
{
    if (m_maximized.has_value() && m_maximized->name == name) {
        m_maximized.reset();
    }
}
