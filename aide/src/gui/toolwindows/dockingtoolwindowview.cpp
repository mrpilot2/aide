#include "dockingtoolwindowview.hpp"

#include <AutoHideDockContainer.h>
#include <AutoHideSideBar.h>
#include <DockAreaTitleBar.h>
#include <DockAreaWidget.h>
#include <DockManager.h>
#include <DockWidget.h>
#include <DockWidgetTab.h>
#include <FloatingDockContainer.h>
#include <algorithm>
#include <array>
#include <vector>

#include <QAction>
#include <QApplication>
#include <QContextMenuEvent>
#include <QEvent>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QScopedValueRollback>
#include <QTimer>
#include <QToolButton>

#include <aide/widgethelptopic.hpp>

#include "toolwindowdragcontroller.hpp"
#include "toolwindowoptionsmenu.hpp"
#include "toolwindowstyle.hpp"

using aide::HierarchicalId;
using aide::ToolWindowAnchor;
using aide::ToolWindowDescriptor;
using aide::ToolWindowSplit;
using aide::ToolWindowViewMode;
using aide::core::ToolWindowPlace;
using aide::core::ToolWindowStretch;
using aide::gui::DockingToolWindowView;
using aide::gui::ToolWindowBarButtons;
using aide::gui::ToolWindowEntry;
using aide::gui::ToolWindowOptionsMenu;
using aide::gui::ToolWindowSizing;

namespace
{
    constexpr char16_t emDash{u'—'};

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

    // Adds the shortcut-carrying actions in @p actions, and in their menus,
    // to @p collected.
    void collectShortcutActions(const QList<QAction*>& actions,
                                QList<QAction*>& collected)
    {
        for (auto* action : actions) {
            if (action->menu() != nullptr) {
                collectShortcutActions(action->menu()->actions(), collected);
            } else if (!action->shortcuts().isEmpty()) {
                collected.append(action);
            }
        }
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

DockingToolWindowView::DockingToolWindowView(QMainWindow& mainWindow,
                                             ads::CDockManager& dockManager,
                                             ToolWindowBars bars)
    : m_mainWindow{mainWindow}
    , m_dockManager{dockManager}
    , m_dragController{std::make_unique<ToolWindowDragController>(
          dockManager,
          [this](const QObject* handle) { return toolWindowOfHandle(handle); },
          [this](const HierarchicalId& id, ToolWindowPlace place) {
              if (m_listener != nullptr) {
                  m_listener->onUserMovesToolWindow(id, place);
              }
          })}
    , m_barButtons{bars, [this] {
                       return removedFromBars();
                   }}
{
    connect(qApp, &QApplication::focusChanged, this,
            [this](QWidget* old, QWidget* now) { onFocusChanged(old, now); });
    hideAutoHideSideBars();
}

std::vector<QAction*> DockingToolWindowView::removedFromBars() const
{
    std::vector<QAction*> removed;
    for (const auto& [name, toolWindow] : m_entries) {
        if (!toolWindow.bar.onBar && toolWindow.activateAction != nullptr) {
            removed.push_back(toolWindow.activateAction);
        }
    }
    return removed;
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
    // Context Help inside the Tool Window resolves to its Help Topic unless
    // a widget in the content has its own.
    aide::setHelpTopic(dockWidget, descriptor.helpTopic());

    auto* hideAction = new QAction(QString{emDash}, dockWidget);
    hideAction->setObjectName(hideActionName(id));
    connect(hideAction, &QAction::triggered, this, [this, id] {
        if (m_listener != nullptr) { m_listener->onUserHidesToolWindow(id); }
    });
    // A right-click on the title opens the options menu.
    dockWidget->tabWidget()->installEventFilter(this);
    dockWidget->tabWidget()->setObjectName(titleBarName(id));
    // The title stays readable: the dock area is at least as wide as it.
    dockWidget->tabWidget()->setElideMode(Qt::ElideNone);
    m_dragController->addHandle(dockWidget->tabWidget());

    m_mainWindow.addAction(activateAction);

    Entry added{id, dockWidget};
    added.activateAction = activateAction;
    added.hideAction     = hideAction;
    added.bar.button     = createBarButton(descriptor);
    added.size.pending   = descriptor.initialSize();
    const auto [it, inserted] =
        m_entries.insert_or_assign(id.name(), std::move(added));
    m_barButtons.move(it->second.bar,
                      ToolWindowPlace{.anchor = descriptor.defaultAnchor(),
                                      .split  = descriptor.defaultSplit()});
    createOptionsMenu(it->second);
    updateTitleBarActions(it->second);
    updateHideToolTip(it->second);
    ToolWindowBarButtons::updateToolTip(it->second.bar, activateAction);
    // Keeps the tooltip in step with Keymap changes to the shortcut.
    connect(activateAction, &QAction::changed, this, [this, name = id.name()] {
        if (const auto found = m_entries.find(name); found != m_entries.end()) {
            ToolWindowBarButtons::updateToolTip(found->second.bar,
                                                found->second.activateAction);
        }
    });
}

QToolButton* DockingToolWindowView::createBarButton(
    const ToolWindowDescriptor& descriptor)
{
    auto* button =
        ToolWindowBarButtons::create(descriptor, m_appearance.showNames);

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

void DockingToolWindowView::setToolWindowOnBar(const HierarchicalId& id,
                                               bool onBar)
{
    auto* toolWindow = entry(id);
    if (toolWindow == nullptr || toolWindow->bar.onBar == onBar) { return; }
    toolWindow->bar.onBar = onBar;
    m_barButtons.move(toolWindow->bar, toolWindow->bar.place);
}

void DockingToolWindowView::setViewMode(const HierarchicalId& id,
                                        ToolWindowViewMode mode)
{
    auto* toolWindow = entry(id);
    if (toolWindow == nullptr || toolWindow->viewMode == mode) { return; }
    toolWindow->viewMode = mode;
    if (!toolWindow->visible || !toolWindow->place.has_value()) { return; }

    // Present a shown Tool Window the new way right away.
    if (const auto size = ToolWindowSizing::shownSize(*toolWindow);
        size.has_value()) {
        toolWindow->size.last = size;
    }
    const QScopedValueRollback movingFocus{m_movingFocus, true};
    showToolWindow(id, *toolWindow->place);
}

void DockingToolWindowView::setVisibleState(Entry& entry, bool visible)
{
    entry.visible = visible;
    ToolWindowBarButtons::setChecked(entry.bar, visible);
}

void DockingToolWindowView::setHideActiveToolWindowAction(QAction* action)
{
    if (m_hideActiveAction != nullptr) {
        disconnect(m_hideActiveAction, nullptr, this, nullptr);
    }
    m_hideActiveAction = action;
    // Keeps the tooltips in step with Keymap changes to the shortcut.
    if (action != nullptr) {
        connect(action, &QAction::changed, this, [this] {
            for (const auto& [name, entry] : m_entries) {
                updateHideToolTip(entry);
            }
        });
    }
    for (const auto& [name, entry] : m_entries) {
        updateHideToolTip(entry);
    }
}

void DockingToolWindowView::updateHideToolTip(const Entry& entry) const
{
    if (entry.hideAction == nullptr) { return; }
    // The hide button hides this Tool Window, which Hide Active Tool Window
    // does while the user works in it.
    const auto shortcut = m_hideActiveAction != nullptr
                              ? m_hideActiveAction->shortcut()
                              : QKeySequence{};
    entry.hideAction->setToolTip(
        shortcut.isEmpty()
            ? tr("Hide")
            : tr("Hide (%1)").arg(shortcut.toString(QKeySequence::NativeText)));
}

void DockingToolWindowView::createOptionsMenu(Entry& entry)
{
    const auto id   = entry.id;
    const auto name = id.name();
    entry.options   = std::make_unique<ToolWindowOptionsMenu>(
        id, *entry.dockWidget,
        ToolWindowOptionsMenu::Handlers{
              .state =
                [this, name] {
                    ToolWindowOptionsMenu::State state;
                    if (const auto it = m_entries.find(name);
                        it != m_entries.end()) {
                        state.viewMode = it->second.viewMode;
                        state.place    = it->second.place;
                    }
                    for (std::size_t i = 0; i < m_stretchActions.size(); ++i) {
                        if (const auto& command = m_stretchActions.at(i);
                            command != nullptr) {
                            state.stretchShortcuts.at(i) = command->shortcut();
                        }
                    }
                    return state;
                },
              .changeViewMode =
                [this, id](ToolWindowViewMode mode) {
                    if (m_listener != nullptr) {
                        m_listener->onUserChangesViewMode(id, mode);
                    }
                },
              .moveTo =
                [this, id](ToolWindowPlace place) {
                    if (m_listener != nullptr) {
                        m_listener->onUserMovesToolWindow(id, place);
                    }
                },
              .stretch =
                [this, id](ToolWindowStretch direction) {
                    stretchToolWindow(id, direction);
                },
              .removeFromBar =
                [this, id] {
                    if (m_listener != nullptr) {
                        m_listener->onUserRemovesFromBar(id);
                    }
                },
              .help =
                [this, id] {
                    if (m_listener != nullptr) {
                        m_listener->onUserWantsHelp(id);
                    }
                }});
}

void DockingToolWindowView::setStretchAction(ToolWindowStretch direction,
                                             QAction* action)
{
    m_stretchActions.at(static_cast<std::size_t>(direction)) = action;
}

void DockingToolWindowView::updateTitleBarActions(const Entry& entry)
{
    if (entry.dockWidget == nullptr) { return; }
    QList<QAction*> actions;
    for (const auto& action : entry.titleActions) {
        if (action != nullptr) { actions.append(action); }
    }
    if (entry.options != nullptr) { actions.append(entry.options->action()); }
    actions.append(entry.hideAction);
    entry.dockWidget->setTitleBarActions(actions);

    // ADS reads the actions when a tab becomes current; refresh a title bar
    // that already shows this Tool Window.
    if (auto* area = entry.dockWidget->dockAreaWidget();
        area != nullptr && area->currentDockWidget() == entry.dockWidget) {
        area->titleBar()->updateDockWidgetActionsButtons();
    }
}

void DockingToolWindowView::addTitleAction(const HierarchicalId& id,
                                           QAction* action)
{
    auto* toolWindow = entry(id);
    if (toolWindow == nullptr || toolWindow->dockWidget == nullptr) {
        delete action;
        return;
    }
    action->setParent(toolWindow->dockWidget);
    toolWindow->titleActions.emplace_back(action);
    updateTitleBarActions(*toolWindow);
}

aide::MenuContainerInterface* DockingToolWindowView::optionsMenu(
    const HierarchicalId& id)
{
    auto* toolWindow = entry(id);
    return toolWindow == nullptr || toolWindow->options == nullptr
               ? nullptr
               : toolWindow->options->clientMenu();
}

void DockingToolWindowView::enableHelp(const HierarchicalId& id)
{
    if (auto* toolWindow = entry(id);
        toolWindow != nullptr && toolWindow->options != nullptr) {
        toolWindow->options->enableHelp();
    }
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
    m_sizing.forgetMaximized(id.name());

    if (auto* dockWidget = it->second.dockWidget.data();
        dockWidget != nullptr) {
        detach(it->second);
        dockWidget->hide();
        dockWidget->deleteLater();
    }
    if (it->second.activateAction != nullptr) {
        m_mainWindow.removeAction(it->second.activateAction);
    }
    m_barButtons.remove(it->second.bar);
    m_entries.erase(it);
}

void DockingToolWindowView::setToolWindowPlace(const HierarchicalId& id,
                                               ToolWindowPlace place)
{
    if (auto* toolWindow = entry(id);
        toolWindow != nullptr && toolWindow->bar.place != place) {
        ToolWindowSizing::forgetSizeIfTurned(*toolWindow, place);
        m_barButtons.move(toolWindow->bar, place);
    }
}

void DockingToolWindowView::showToolWindow(const HierarchicalId& id,
                                           ToolWindowPlace place)
{
    auto* toolWindow = entry(id);
    if (toolWindow == nullptr || toolWindow->dockWidget == nullptr) { return; }

    if (toolWindow->place != place) { m_sizing.restoreMaximized(id.name()); }
    ToolWindowSizing::forgetSizeIfTurned(*toolWindow, place);
    m_sizing.takeSizeToShow(*toolWindow, place);
    if (toolWindow->place != place ||
        toolWindow->placedMode != toolWindow->viewMode) {
        placeAndWatch(*toolWindow, place);
    }
    if (toolWindow->bar.place != place) {
        m_barButtons.move(toolWindow->bar, place);
    }
    toolWindow->dockWidget->toggleView(true);
    toolWindow->dockWidget->setAsCurrentTab();
    setVisibleState(*toolWindow, true);
    if (isFloating(toolWindow->placedMode)) {
        showFloatingWindow(*toolWindow);
    } else if (toolWindow->placedMode == ToolWindowViewMode::DockUnpinned) {
        hideAutoHideSideBars();
    } else if (toolWindow->size.pending.has_value()) {
        // An area shown again at its old size gets no resize event.
        applyPendingSizeLater(id.name());
    }
}

void DockingToolWindowView::applyPendingSizeLater(const std::string& name)
{
    QTimer::singleShot(0, this, [this, name] {
        if (const auto it = m_entries.find(name); it != m_entries.end()) {
            ToolWindowSizing::applyPendingSize(it->second);
        }
    });
}

void DockingToolWindowView::hideToolWindow(const HierarchicalId& id)
{
    if (auto* toolWindow = entry(id);
        toolWindow != nullptr && toolWindow->dockWidget != nullptr) {
        m_sizing.restoreMaximized(id.name());
        m_sizing.rememberShownSize(*toolWindow);
        // The focus goes back to the central area, before Qt would pass it
        // on to the next widget, which may be in another Tool Window.
        if (auto* central = m_dockManager.centralWidget();
            central != nullptr && hasFocus(id)) {
            const QScopedValueRollback movingFocus{m_movingFocus, true};
            focusTarget(*central)->setFocus(Qt::OtherFocusReason);
            if (isFloating(toolWindow->placedMode)) {
                m_mainWindow.activateWindow();
            }
        }
        toolWindow->dockWidget->toggleView(false);
        setVisibleState(*toolWindow, false);
    }
}

void DockingToolWindowView::focusToolWindow(const HierarchicalId& id)
{
    if (auto* toolWindow = entry(id);
        toolWindow != nullptr && toolWindow->dockWidget != nullptr) {
        if (toolWindow->place.has_value() &&
            isFloating(toolWindow->placedMode)) {
            auto* window = toolWindow->dockWidget->window();
            window->raise();
            window->activateWindow();
        }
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
    return m_sizing.sizeOf(*toolWindow);
}

void DockingToolWindowView::setToolWindowSize(const HierarchicalId& id,
                                              std::optional<int> size)
{
    auto* toolWindow = entry(id);
    if (toolWindow == nullptr) { return; }
    m_sizing.setSize(*toolWindow, size);
    if (size.has_value() &&
        ToolWindowSizing::shownSize(*toolWindow).has_value()) {
        applyPendingSizeLater(id.name());
    }
}

void DockingToolWindowView::setAppearance(
    const core::ToolWindowAppearance& appearance)
{
    const bool relayout =
        appearance.sideBySideLeft != m_appearance.sideBySideLeft ||
        appearance.sideBySideRight != m_appearance.sideBySideRight ||
        appearance.widescreen != m_appearance.widescreen;
    if (const auto maximized = m_sizing.maximized(); relayout && maximized) {
        m_sizing.restoreMaximized(*maximized);
    }
    m_appearance = appearance;
    m_sizing.setSizePerToolWindow(appearance.sizePerToolWindow);
    m_dragController->setAppearance(appearance);

    m_barButtons.setBarsShown(appearance.showBars);
    for (const auto& [name, toolWindow] : m_entries) {
        if (toolWindow.bar.button != nullptr &&
            toolWindow.activateAction != nullptr) {
            ToolWindowBarButtons::style(*toolWindow.bar.button,
                                        toolWindow.activateAction->text(),
                                        appearance.showNames);
        }
    }
    if (relayout) { placeAllAgain(); }
}

void DockingToolWindowView::placeAllAgain()
{
    // Take every placed Tool Window out of the dock manager; the emptied
    // dock areas go away. Hidden ones are placed when they are shown next.
    std::vector<Entry*> shown;
    for (auto& [name, toolWindow] : m_entries) {
        auto* dockWidget = toolWindow.dockWidget.data();
        // The layout doesn't concern overlays and floating windows.
        if (!toolWindow.place.has_value() || dockWidget == nullptr ||
            toolWindow.placedMode != ToolWindowViewMode::DockPinned) {
            continue;
        }
        if (toolWindow.visible) {
            if (const auto size = ToolWindowSizing::shownSize(toolWindow);
                size.has_value()) {
                toolWindow.size.pending = size;
            }
            shown.push_back(&toolWindow);
        }
        m_dockManager.removeDockWidget(dockWidget);
        // Its dock area may be deleted; the view deletes a parentless dock
        // widget that is never placed again.
        dockWidget->setParent(nullptr);
    }
    for (auto& [name, toolWindow] : m_entries) {
        if (!toolWindow.visible &&
            toolWindow.placedMode == ToolWindowViewMode::DockPinned) {
            toolWindow.place.reset();
        }
    }
    for (auto* toolWindow : shown) {
        const auto place = toolWindow->place;
        if (!place.has_value()) { continue; }
        toolWindow->place.reset();
        placeAndWatch(*toolWindow, *place);
        toolWindow->dockWidget->toggleView(true);
        toolWindow->dockWidget->setAsCurrentTab();
    }
}

void DockingToolWindowView::placeAndWatch(Entry& entry, ToolWindowPlace place)
{
    placeDockWidget(entry, place);
    watchTitleBar(entry);
    // The title bar's free space drags a docked Tool Window too.
    if (auto* area = entry.dockWidget->dockAreaWidget();
        area != nullptr && !isFloating(entry.placedMode)) {
        m_dragController->addHandle(area->titleBar());
    }
}

bool DockingToolWindowView::eventFilter(QObject* watched, QEvent* event)
{
    if (handleFloatingWindowEvent(watched, event)) { return true; }
    if (event->type() == QEvent::ContextMenu &&
        showOptionsMenuFor(watched, event)) {
        return true;
    }
    if (event->type() == QEvent::Resize) { onDockWidgetResized(watched); }
    return QObject::eventFilter(watched, event);
}

bool DockingToolWindowView::handleFloatingWindowEvent(QObject* watched,
                                                      QEvent* event)
{
    const auto* floating = entryOfFloatingWindow(watched);
    if (floating == nullptr) { return false; }
    if (event->type() == QEvent::Close) {
        // Closing the window hides the Tool Window.
        event->ignore();
        if (m_listener != nullptr) {
            m_listener->onUserHidesToolWindow(floating->id);
        }
        return true;
    }
    // ADS docks a floating window the user moves over the dock manager;
    // only the six places are allowed (ADR 0002), so moving it does
    // nothing but move it.
    return event->type() == QEvent::Move && event->spontaneous();
}

bool DockingToolWindowView::showOptionsMenuFor(QObject* watched,
                                               const QEvent* event) const
{
    const auto* contextEvent = dynamic_cast<const QContextMenuEvent*>(event);
    const auto* toolWindow   = entryForContextMenu(watched);
    if (contextEvent == nullptr || toolWindow == nullptr ||
        toolWindow->options == nullptr) {
        return false;
    }
    toolWindow->options->popup(contextEvent->globalPos());
    return true;
}

void DockingToolWindowView::onDockWidgetResized(const QObject* watched)
{
    for (auto& [name, toolWindow] : m_entries) {
        if (toolWindow.dockWidget != watched) { continue; }
        if (toolWindow.visible) {
            // Kept for when the main window hides on exit, when the
            // shown size can't be read any more.
            if (const auto size = ToolWindowSizing::shownSize(toolWindow);
                size.has_value()) {
                toolWindow.size.last = size;
            }
            if (m_listener != nullptr) {
                m_listener->onToolWindowResized(toolWindow.id);
            }
        }
        if (toolWindow.size.pending.has_value() &&
            toolWindow.place.has_value()) {
            // Resize the splitter once the current layout pass is done.
            applyPendingSizeLater(name);
        }
    }
}

const DockingToolWindowView::Entry* DockingToolWindowView::entryForContextMenu(
    QObject* watched) const
{
    const ads::CDockWidget* dockWidget{nullptr};
    if (const auto* titleBar = qobject_cast<ads::CDockAreaTitleBar*>(watched);
        titleBar != nullptr && titleBar->dockAreaWidget() != nullptr) {
        dockWidget = titleBar->dockAreaWidget()->currentDockWidget();
    } else if (const auto* tab = qobject_cast<ads::CDockWidgetTab*>(watched);
               tab != nullptr) {
        dockWidget = tab->dockWidget();
    }
    if (dockWidget == nullptr) { return nullptr; }

    for (const auto& [name, toolWindow] : m_entries) {
        if (toolWindow.dockWidget == dockWidget) { return &toolWindow; }
    }
    return nullptr;
}

void DockingToolWindowView::watchTitleBar(const Entry& entry)
{
    if (entry.dockWidget == nullptr) { return; }
    if (auto* area = entry.dockWidget->dockAreaWidget(); area != nullptr) {
        // Installing the same filter again only moves it to the front.
        area->titleBar()->installEventFilter(this);
    }
}

void DockingToolWindowView::placeDockWidget(Entry& entry, ToolWindowPlace place)
{
    auto* dockWidget = entry.dockWidget.data();
    detach(entry);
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

ads::CDockAreaWidget* DockingToolWindowView::areaAt(ToolWindowPlace place,
                                                    const Entry& except) const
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

void DockingToolWindowView::stretchToolWindow(const HierarchicalId& id,
                                              ToolWindowStretch direction)
{
    if (auto* toolWindow = entry(id); toolWindow != nullptr) {
        ToolWindowSizing::stretch(*toolWindow, direction);
    }
}

void DockingToolWindowView::toggleMaximized(const HierarchicalId& id)
{
    if (const auto maximized = m_sizing.maximized()) {
        m_sizing.restoreMaximized(*maximized);
        if (*maximized == id.name()) { return; }
    }
    if (auto* toolWindow = entry(id); toolWindow != nullptr) {
        m_sizing.maximize(*toolWindow);
    }
}

void DockingToolWindowView::onFocusChanged(QWidget* old, QWidget* now)
{
    if (now == nullptr || m_listener == nullptr || m_movingFocus) { return; }
    for (const auto& [name, toolWindow] : m_entries) {
        if (toolWindow.dockWidget != nullptr &&
            (toolWindow.dockWidget == now ||
             toolWindow.dockWidget->isAncestorOf(now))) {
            m_listener->onToolWindowFocused(toolWindow.id);
            break;
        }
    }
    hideUnpinnedLeftBy(old, now);
}

void DockingToolWindowView::hideUnpinnedLeftBy(QWidget* old, QWidget* now)
{
    if (old == nullptr) { return; }
    std::vector<HierarchicalId> left;
    for (const auto& [name, toolWindow] : m_entries) {
        auto* dockWidget = toolWindow.dockWidget.data();
        if (!toolWindow.visible || !toolWindow.place.has_value() ||
            toolWindow.placedMode != ToolWindowViewMode::DockUnpinned ||
            dockWidget == nullptr) {
            continue;
        }
        // The overlay holds the title bar as well as the content.
        const QWidget* overlay = dockWidget->autoHideDockContainer();
        if (overlay == nullptr) { overlay = dockWidget; }
        const auto inside = [overlay](const QWidget* widget) {
            return widget == overlay || overlay->isAncestorOf(widget);
        };
        if (inside(old) && !inside(now)) { left.push_back(toolWindow.id); }
    }
    // Hiding changes the entries, so not while iterating them.
    for (const auto& id : left) {
        if (m_listener != nullptr) { m_listener->onUserHidesToolWindow(id); }
    }
}

void DockingToolWindowView::detach(Entry& entry)
{
    auto* dockWidget = entry.dockWidget.data();
    if (!entry.place.has_value() || dockWidget == nullptr) {
        entry.place.reset();
        return;
    }
    const QScopedValueRollback movingFocus{m_movingFocus, true};
    // Maximizing resized the splitters around its dock area.
    m_sizing.restoreMaximized(entry.id.name());
    // ADS lets go of an auto-hide dock widget only after docking it again.
    if (dockWidget->isAutoHide()) { dockWidget->setAutoHide(false); }
    m_dockManager.removeDockWidget(dockWidget);
    // Its dock area, overlay or floating window may be deleted; the view
    // deletes a parentless dock widget that is never placed again.
    dockWidget->setParent(nullptr);
    entry.place.reset();
}

void DockingToolWindowView::placeUnpinned(Entry& entry, ToolWindowPlace place)
{
    auto* container = m_dockManager.addAutoHideDockWidget(
        sideBarOf(place.anchor), entry.dockWidget);
    if (container != nullptr) {
        container->setSize(entry.size.pending.value_or(
            entry.size.last.value_or(defaultUnpinnedSize)));
        // ADS gives every overlay its pin button, which would dock the
        // Tool Window behind the Tool Window Manager's back.
        if (auto* area = container->dockAreaWidget(); area != nullptr) {
            area->titleBar()
                ->button(ads::TitleBarButtonAutoHide)
                ->setShowInTitleBar(false);
        }
    }
    entry.size.pending.reset();
    hideAutoHideSideBars();
}

void DockingToolWindowView::placeFloating(Entry& entry)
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
    floating->installEventFilter(this);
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

void DockingToolWindowView::showFloatingWindow(const Entry& entry) const
{
    auto* floating = entry.dockWidget->floatingDockContainer();
    if (floating == nullptr) { return; }
    // The main window's shortcuts, Context Help among them, work in the
    // floating window too; the Keymap may have added some since.
    floating->addActions(shortcutActions());
    floating->show();
    floating->raise();
}

QList<QAction*> DockingToolWindowView::shortcutActions() const
{
    QList<QAction*> actions;
    collectShortcutActions(m_mainWindow.actions(), actions);
    if (const auto* menuBar =
            qobject_cast<QMenuBar*>(m_mainWindow.menuWidget());
        menuBar != nullptr) {
        collectShortcutActions(menuBar->actions(), actions);
    }
    return actions;
}

const DockingToolWindowView::Entry*
DockingToolWindowView::entryOfFloatingWindow(const QObject* window) const
{
    for (const auto& [name, toolWindow] : m_entries) {
        if (toolWindow.dockWidget != nullptr && toolWindow.place.has_value() &&
            isFloating(toolWindow.placedMode) &&
            toolWindow.dockWidget->floatingDockContainer() == window) {
            return &toolWindow;
        }
    }
    return nullptr;
}

void DockingToolWindowView::hideAutoHideSideBars() const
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
            // A floating window is moved as a window, not dragged.
            if (toolWindow.place.has_value() &&
                isFloating(toolWindow.placedMode)) {
                return {};
            }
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
