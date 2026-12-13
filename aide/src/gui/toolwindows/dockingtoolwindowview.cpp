#include "dockingtoolwindowview.hpp"

#include <DockAreaTitleBar.h>
#include <DockAreaWidget.h>
#include <DockManager.h>
#include <DockWidget.h>
#include <DockWidgetTab.h>

#include <QAction>
#include <QApplication>
#include <QEvent>
#include <QMainWindow>
#include <QSplitter>
#include <QTimer>
#include <QToolButton>

#include "toolwindowdragcontroller.hpp"

using aide::HierarchicalId;
using aide::ToolWindowAnchor;
using aide::ToolWindowDescriptor;
using aide::ToolWindowSplit;
using aide::core::ToolWindowPlace;
using aide::gui::DockingToolWindowView;

namespace
{
    constexpr char16_t emDash{u'—'};

    QString barButtonName(const HierarchicalId& id)
    {
        return QStringLiteral("aide_toolWindowBarButton/%1")
            .arg(QString::fromStdString(id.name()));
    }

    QString titleBarName(const HierarchicalId& id)
    {
        return QStringLiteral("aide_toolWindowTitleBar/%1")
            .arg(QString::fromStdString(id.name()));
    }

    QString hideActionName(const HierarchicalId& id)
    {
        return QStringLiteral("aide_hideToolWindow/%1")
            .arg(QString::fromStdString(id.name()));
    }

    // The widget activating a Tool Window focuses: its content if that takes
    // focus, else the first descendant that does, else the dock widget.
    QWidget* focusTarget(ads::CDockWidget& dockWidget)
    {
        auto* content = dockWidget.widget();
        if (content == nullptr) { return &dockWidget; }
        if (content->focusPolicy() != Qt::NoFocus) { return content; }

        const auto children = content->findChildren<QWidget*>();
        for (auto* child : children) {
            if ((child->focusPolicy() & Qt::TabFocus) != 0 &&
                child->isVisibleTo(content)) {
                return child;
            }
        }
        return &dockWidget;
    }

    // Where a place's dock area goes relative to the area of its Anchor's
    // other Split: Primary is above Secondary at Left and Right, and left of
    // it at Bottom.
    ads::DockWidgetArea sideOfSibling(ToolWindowPlace place)
    {
        const bool primary = place.split == ToolWindowSplit::Primary;
        if (place.anchor == ToolWindowAnchor::Bottom) {
            return primary ? ads::LeftDockWidgetArea : ads::RightDockWidgetArea;
        }
        return primary ? ads::TopDockWidgetArea : ads::BottomDockWidgetArea;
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
} // namespace

DockingToolWindowView::DockingToolWindowView(QMainWindow& mainWindow,
                                             ads::CDockManager& dockManager,
                                             ToolWindowBars bars)
    : m_mainWindow{mainWindow}
    , m_dockManager{dockManager}
    , m_bars{bars}
    , m_dragController{std::make_unique<ToolWindowDragController>(
          dockManager,
          [this](const QObject* handle) { return toolWindowOfHandle(handle); },
          [this](const HierarchicalId& id, ToolWindowPlace place) {
              if (m_listener != nullptr) {
                  m_listener->onUserMovesToolWindow(id, place);
              }
          })}
{
    connect(qApp, &QApplication::focusChanged, this,
            [this](QWidget* /*old*/, QWidget* now) { onFocusChanged(now); });
}

DockingToolWindowView::~DockingToolWindowView()
{
    // Dock widgets that were never shown are not in the dock manager yet,
    // so nothing else deletes them.
    for (auto& [name, entry] : m_entries) {
        if (entry.dockWidget != nullptr &&
            entry.dockWidget->parentWidget() == nullptr) {
            delete entry.dockWidget;
        }
    }
}

void DockingToolWindowView::setListener(core::ToolWindowViewListener* listener)
{
    m_listener = listener;
}

void DockingToolWindowView::addToolWindow(
    const ToolWindowDescriptor& descriptor, QAction* activateAction)
{
    const auto& id   = descriptor.id();
    auto* dockWidget = new ads::CDockWidget(&m_dockManager, descriptor.title());
    dockWidget->setObjectName(QString::fromStdString(id.name()));
    dockWidget->setIcon(descriptor.icon());
    // Dragging the title bar, floating and ADS's own closing stay off; the
    // hide button below goes through the Tool Window Manager.
    dockWidget->setFeatures(ads::CDockWidget::NoDockWidgetFeatures);
    dockWidget->installEventFilter(this);

    auto* hideAction = new QAction(QString{emDash}, dockWidget);
    hideAction->setObjectName(hideActionName(id));
    connect(hideAction, &QAction::triggered, this, [this, id = id] {
        if (m_listener != nullptr) { m_listener->onUserHidesToolWindow(id); }
    });
    dockWidget->setTitleBarActions({hideAction});
    dockWidget->tabWidget()->setObjectName(titleBarName(id));
    m_dragController->addHandle(dockWidget->tabWidget());

    m_mainWindow.addAction(activateAction);

    const auto [it, inserted] = m_entries.insert_or_assign(
        id.name(), Entry{.id             = id,
                         .dockWidget     = dockWidget,
                         .activateAction = activateAction,
                         .hideAction     = hideAction,
                         .barButton      = createBarButton(descriptor),
                         .barPlace       = {},
                         .visible        = false,
                         .place          = std::nullopt,
                         .pendingSize    = descriptor.initialSize(),
                         .lastSize       = std::nullopt});
    moveBarButton(it->second,
                  ToolWindowPlace{.anchor = descriptor.defaultAnchor(),
                                  .split  = descriptor.defaultSplit()});
    updateHideToolTip(it->second);
    updateBarButtonToolTip(it->second);
    // Keeps the tooltip in step with Keymap changes to the shortcut.
    connect(activateAction, &QAction::changed, this, [this, name = id.name()] {
        if (const auto found = m_entries.find(name); found != m_entries.end()) {
            updateHideToolTip(found->second);
            updateBarButtonToolTip(found->second);
        }
    });
}

QToolButton* DockingToolWindowView::createBarButton(
    const ToolWindowDescriptor& descriptor)
{
    auto* button = new QToolButton;
    button->setObjectName(barButtonName(descriptor.id()));
    button->setAutoRaise(true);
    button->setCheckable(true);
    // Clicking a bar button leaves the focus where it is, so a click on the
    // button of a focused Tool Window hides it.
    button->setFocusPolicy(Qt::NoFocus);
    if (descriptor.icon().isNull()) {
        button->setText(descriptor.title().left(1));
        button->setToolButtonStyle(Qt::ToolButtonTextOnly);
    } else {
        button->setIcon(descriptor.icon());
        button->setToolButtonStyle(Qt::ToolButtonIconOnly);
    }

    connect(button, &QToolButton::clicked, this,
            [this, name = descriptor.id().name()] {
                const auto found = m_entries.find(name);
                if (found == m_entries.end()) { return; }
                const auto id = found->second.id;
                if (m_listener != nullptr) {
                    m_listener->onUserTogglesToolWindow(id);
                }
                // The listener may have refused, or unregistered the window.
                if (auto* toolWindow = entry(id); toolWindow != nullptr) {
                    setVisibleState(*toolWindow, toolWindow->visible);
                }
            });
    return button;
}

void DockingToolWindowView::moveBarButton(Entry& entry,
                                          ToolWindowPlace place) const
{
    if (entry.barButton == nullptr) { return; }
    m_bars.at(entry.barPlace.anchor)->removeButton(entry.barButton);
    entry.barPlace = place;
    m_bars.at(place.anchor)->addButton(entry.barButton, place.split);
}

void DockingToolWindowView::setVisibleState(Entry& entry, bool visible)
{
    entry.visible = visible;
    if (entry.barButton != nullptr) { entry.barButton->setChecked(visible); }
}

void DockingToolWindowView::updateBarButtonToolTip(const Entry& entry)
{
    if (entry.barButton == nullptr || entry.activateAction == nullptr) {
        return;
    }
    const auto& title   = entry.activateAction->text();
    const auto shortcut = entry.activateAction->shortcut();
    entry.barButton->setToolTip(
        shortcut.isEmpty()
            ? title
            : QStringLiteral("%1 (%2)").arg(
                  title, shortcut.toString(QKeySequence::NativeText)));
}

void DockingToolWindowView::updateHideToolTip(const Entry& entry)
{
    if (entry.hideAction == nullptr) { return; }
    const auto shortcut = entry.activateAction != nullptr
                              ? entry.activateAction->shortcut()
                              : QKeySequence{};
    entry.hideAction->setToolTip(
        shortcut.isEmpty()
            ? tr("Hide")
            : tr("Hide (%1)").arg(shortcut.toString(QKeySequence::NativeText)));
}

void DockingToolWindowView::setContent(const HierarchicalId& id,
                                       QWidget* content)
{
    if (auto* toolWindow = entry(id);
        toolWindow != nullptr && toolWindow->dockWidget != nullptr) {
        toolWindow->dockWidget->setWidget(content,
                                          ads::CDockWidget::ForceNoScrollArea);
    }
}

void DockingToolWindowView::removeToolWindow(const HierarchicalId& id)
{
    const auto it = m_entries.find(id.name());
    if (it == m_entries.end()) { return; }

    if (auto* dockWidget = it->second.dockWidget.data();
        dockWidget != nullptr) {
        if (it->second.place.has_value()) {
            m_dockManager.removeDockWidget(dockWidget);
        }
        dockWidget->hide();
        dockWidget->deleteLater();
    }
    if (it->second.activateAction != nullptr) {
        m_mainWindow.removeAction(it->second.activateAction);
    }
    if (auto* button = it->second.barButton.data(); button != nullptr) {
        m_bars.at(it->second.barPlace.anchor)->removeButton(button);
        button->hide();
        // Later, as a click on this very button may have led here.
        button->deleteLater();
    }
    m_entries.erase(it);
}

void DockingToolWindowView::setToolWindowPlace(const HierarchicalId& id,
                                               ToolWindowPlace place)
{
    if (auto* toolWindow = entry(id);
        toolWindow != nullptr && toolWindow->barPlace != place) {
        forgetSizeIfTurned(*toolWindow, place);
        moveBarButton(*toolWindow, place);
    }
}

void DockingToolWindowView::forgetSizeIfTurned(Entry& entry,
                                               ToolWindowPlace place)
{
    // A width doesn't make a good height: a Tool Window moved between a side
    // and Bottom gets the size ADS gives it at its new place.
    if (sizeOrientation(entry.barPlace.anchor) !=
        sizeOrientation(place.anchor)) {
        entry.pendingSize.reset();
        entry.lastSize.reset();
    }
}

void DockingToolWindowView::showToolWindow(const HierarchicalId& id,
                                           ToolWindowPlace place)
{
    auto* toolWindow = entry(id);
    if (toolWindow == nullptr || toolWindow->dockWidget == nullptr) { return; }

    forgetSizeIfTurned(*toolWindow, place);
    if (toolWindow->place != place) {
        placeDockWidget(*toolWindow, place);
        // The title bar's free space drags the Tool Window too.
        if (auto* area = toolWindow->dockWidget->dockAreaWidget();
            area != nullptr) {
            m_dragController->addHandle(area->titleBar());
        }
    }
    if (toolWindow->barPlace != place) { moveBarButton(*toolWindow, place); }
    toolWindow->dockWidget->toggleView(true);
    toolWindow->dockWidget->setAsCurrentTab();
    setVisibleState(*toolWindow, true);
}

void DockingToolWindowView::hideToolWindow(const HierarchicalId& id)
{
    if (auto* toolWindow = entry(id);
        toolWindow != nullptr && toolWindow->dockWidget != nullptr) {
        if (const auto size = shownSize(*toolWindow); size.has_value()) {
            toolWindow->lastSize = size;
        }
        toolWindow->dockWidget->toggleView(false);
        setVisibleState(*toolWindow, false);
    }
}

void DockingToolWindowView::focusToolWindow(const HierarchicalId& id)
{
    if (auto* toolWindow = entry(id);
        toolWindow != nullptr && toolWindow->dockWidget != nullptr) {
        focusTarget(*toolWindow->dockWidget)->setFocus(Qt::OtherFocusReason);
    }
}

bool DockingToolWindowView::hasFocus(const HierarchicalId& id) const
{
    const auto* toolWindow = entry(id);
    if (toolWindow == nullptr || toolWindow->dockWidget == nullptr) {
        return false;
    }
    auto* focused = QApplication::focusWidget();
    return focused != nullptr &&
           (focused == toolWindow->dockWidget ||
            toolWindow->dockWidget->isAncestorOf(focused));
}

std::optional<int> DockingToolWindowView::toolWindowSize(
    const HierarchicalId& id) const
{
    const auto* toolWindow = entry(id);
    if (toolWindow == nullptr) { return {}; }
    // A size not applied yet is the one the user will see.
    if (toolWindow->pendingSize.has_value()) { return toolWindow->pendingSize; }
    if (const auto size = shownSize(*toolWindow); size.has_value()) {
        return size;
    }
    return toolWindow->lastSize;
}

std::optional<int> DockingToolWindowView::shownSize(const Entry& entry)
{
    if (!entry.place.has_value() || entry.dockWidget == nullptr ||
        !entry.dockWidget->isVisible()) {
        return {};
    }
    // The dock area is what applyPendingSize() sizes in its splitter.
    const auto* area = entry.dockWidget->dockAreaWidget();
    if (area == nullptr) { return {}; }
    return sizeOrientation(entry.place->anchor) == Qt::Horizontal
               ? area->width()
               : area->height();
}

bool DockingToolWindowView::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() == QEvent::Resize) {
        for (auto& [name, toolWindow] : m_entries) {
            if (toolWindow.dockWidget == watched && toolWindow.visible) {
                // Kept for when the main window hides on exit, when the
                // shown size can't be read any more.
                if (const auto size = shownSize(toolWindow); size.has_value()) {
                    toolWindow.lastSize = size;
                }
                if (m_listener != nullptr) {
                    m_listener->onToolWindowResized(toolWindow.id);
                }
            }
            if (toolWindow.dockWidget == watched &&
                toolWindow.pendingSize.has_value() &&
                toolWindow.place.has_value()) {
                // Resize the splitter once the current layout pass is done.
                QTimer::singleShot(0, this, [this, key = name] {
                    if (const auto it = m_entries.find(key);
                        it != m_entries.end()) {
                        applyPendingSize(it->second);
                    }
                });
            }
        }
    }
    return QObject::eventFilter(watched, event);
}

void DockingToolWindowView::placeDockWidget(Entry& entry, ToolWindowPlace place)
{
    auto* dockWidget = entry.dockWidget.data();
    if (entry.place.has_value()) { m_dockManager.removeDockWidget(dockWidget); }
    entry.place = place;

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
        m_dockManager.addDockWidget(sideOfSibling(place), dockWidget, sibling);
        return;
    }

    auto* central = m_dockManager.centralWidget() != nullptr
                        ? m_dockManager.centralWidget()->dockAreaWidget()
                        : nullptr;
    switch (place.anchor) {
    case ToolWindowAnchor::Left:
        m_dockManager.addDockWidget(ads::LeftDockWidgetArea, dockWidget,
                                    central);
        break;
    case ToolWindowAnchor::Right:
        m_dockManager.addDockWidget(ads::RightDockWidgetArea, dockWidget,
                                    central);
        break;
    case ToolWindowAnchor::Bottom:
        // Below everything, so the bottom area spans the full width.
        m_dockManager.addDockWidget(ads::BottomDockWidgetArea, dockWidget);
        break;
    }
}

ads::CDockAreaWidget* DockingToolWindowView::areaAt(ToolWindowPlace place,
                                                    const Entry& except) const
{
    for (const auto& [name, other] : m_entries) {
        if (&other == &except || other.place != place ||
            other.dockWidget == nullptr) {
            continue;
        }
        if (auto* area = other.dockWidget->dockAreaWidget(); area != nullptr) {
            return area;
        }
    }
    return nullptr;
}

void DockingToolWindowView::applyPendingSize(Entry& entry)
{
    if (!entry.pendingSize.has_value() || !entry.place.has_value() ||
        entry.dockWidget == nullptr) {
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

        const int wanted = *entry.pendingSize;
        const int total  = sizes[index] + sizes[other];
        if (total <= wanted) { return; }
        sizes[other] = total - wanted;
        sizes[index] = wanted;
        splitter->setSizes(sizes);
        entry.pendingSize.reset();
        return;
    }
}

void DockingToolWindowView::onFocusChanged(QWidget* now)
{
    if (now == nullptr || m_listener == nullptr) { return; }
    for (const auto& [name, toolWindow] : m_entries) {
        if (toolWindow.dockWidget != nullptr &&
            (toolWindow.dockWidget == now ||
             toolWindow.dockWidget->isAncestorOf(now))) {
            m_listener->onToolWindowFocused(toolWindow.id);
            return;
        }
    }
}

std::optional<HierarchicalId> DockingToolWindowView::toolWindowOfHandle(
    const QObject* handle) const
{
    // A title bar drags whichever of its area's Tool Windows is shown.
    const ads::CDockWidget* dragged{nullptr};
    if (const auto* titleBar =
            qobject_cast<const ads::CDockAreaTitleBar*>(handle);
        titleBar != nullptr && titleBar->dockAreaWidget() != nullptr) {
        dragged = titleBar->dockAreaWidget()->currentDockWidget();
    }

    for (const auto& [name, toolWindow] : m_entries) {
        if (toolWindow.dockWidget == nullptr) { continue; }
        if (toolWindow.dockWidget == dragged ||
            toolWindow.dockWidget->tabWidget() == handle) {
            return toolWindow.id;
        }
    }
    return {};
}

DockingToolWindowView::Entry* DockingToolWindowView::entry(
    const HierarchicalId& id)
{
    const auto it = m_entries.find(id.name());
    return it == m_entries.end() ? nullptr : &it->second;
}

const DockingToolWindowView::Entry* DockingToolWindowView::entry(
    const HierarchicalId& id) const
{
    const auto it = m_entries.find(id.name());
    return it == m_entries.end() ? nullptr : &it->second;
}
