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
#include <optional>
#include <ranges>
#include <utility>
#include <vector>

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QContextMenuEvent>
#include <QEvent>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QScopedValueRollback>
#include <QSplitter>
#include <QTimer>
#include <QToolButton>

#include <aide/widgethelptopic.hpp>

#include "toolwindowdragcontroller.hpp"

using aide::HierarchicalId;
using aide::ToolWindowAnchor;
using aide::ToolWindowDescriptor;
using aide::ToolWindowSplit;
using aide::ToolWindowViewMode;
using aide::core::ToolWindowPlace;
using aide::core::ToolWindowStretch;
using aide::gui::DockingToolWindowView;

namespace
{
    constexpr char16_t emDash{u'—'};
    constexpr char16_t verticalEllipsis{u'⋮'};
    constexpr char16_t midlineEllipsis{u'⋯'};

    // The width or height of a Dock Unpinned Tool Window without a size.
    constexpr int defaultUnpinnedSize{300};
    // The smallest size a floating Tool Window opens with.
    constexpr QSize minimumFloatingSize{400, 300};

    bool isFloating(ToolWindowViewMode mode)
    {
        return mode == ToolWindowViewMode::Float ||
               mode == ToolWindowViewMode::Window;
    }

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

    // View Mode lists the modes in this order.
    constexpr std::array allViewModes{
        ToolWindowViewMode::DockPinned,
        ToolWindowViewMode::DockUnpinned,
        ToolWindowViewMode::Float,
        ToolWindowViewMode::Window,
    };

    // Move To lists the places in this order.
    constexpr std::array allPlaces{
        ToolWindowPlace{.anchor = ToolWindowAnchor::Left,
                        .split  = ToolWindowSplit::Primary},
        ToolWindowPlace{.anchor = ToolWindowAnchor::Left,
                        .split  = ToolWindowSplit::Secondary},
        ToolWindowPlace{.anchor = ToolWindowAnchor::Right,
                        .split  = ToolWindowSplit::Primary},
        ToolWindowPlace{.anchor = ToolWindowAnchor::Right,
                        .split  = ToolWindowSplit::Secondary},
        ToolWindowPlace{.anchor = ToolWindowAnchor::Bottom,
                        .split  = ToolWindowSplit::Primary},
        ToolWindowPlace{.anchor = ToolWindowAnchor::Bottom,
                        .split  = ToolWindowSplit::Secondary},
    };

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

    QString optionsActionName(const HierarchicalId& id)
    {
        return QStringLiteral("aide_toolWindowOptions/%1")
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

    // The splitter whose edge a Resize command moves, and the index of the
    // part holding child in it. Across the Anchor the edge facing the
    // central area may be in an outer splitter; along it, the edge to the
    // other Split is in the dock area's own one.
    std::pair<QSplitter*, int> stretchSplitter(QWidget* child,
                                               Qt::Orientation orientation,
                                               bool acrossAnchor)
    {
        while (child != nullptr) {
            auto* splitter = qobject_cast<QSplitter*>(child->parentWidget());
            if (splitter == nullptr) { break; }
            if (splitter->orientation() == orientation) {
                return {splitter, splitter->indexOf(child)};
            }
            if (!acrossAnchor) { break; }
            child = splitter;
        }
        return {nullptr, -1};
    }

    // The sizes of splitter with the edge between the parts index and other
    // moved by stretchStep, or nothing if it cannot move.
    std::optional<QList<int>> stretchedSizes(const QSplitter& splitter,
                                             int index, int other,
                                             bool towardsHigher)
    {
        auto sizes = splitter.sizes();
        if (index < 0 || other < 0 || other >= sizes.size() ||
            !splitter.widget(other)->isVisibleTo(&splitter)) {
            return std::nullopt;
        }
        // Moving the edge towards the neighbour shrinks it.
        const bool grows    = towardsHigher == (other > index);
        const int growing   = grows ? index : other;
        const int shrinking = grows ? other : index;
        const int step      = std::min(stretchStep, sizes[shrinking] - 1);
        if (step <= 0) { return std::nullopt; }
        sizes[growing] += step;
        sizes[shrinking] -= step;
        return sizes;
    }

    // The sizes of splitter with the part at index taking all the space the
    // visible parts have; the others shrink to their minimum.
    QList<int> sizesMaximizing(const QSplitter& splitter, int index)
    {
        auto sizes = splitter.sizes();
        int total{0};
        for (qsizetype i = 0; i < sizes.size(); ++i) {
            if (!splitter.widget(static_cast<int>(i))->isVisibleTo(&splitter)) {
                continue;
            }
            total += sizes[i];
            sizes[i] = 0;
        }
        sizes[index] = total;
        return sizes;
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
            [this](QWidget* old, QWidget* now) { onFocusChanged(old, now); });
    createMoreButton();
    hideAutoHideSideBars();
}

void DockingToolWindowView::createMoreButton()
{
    auto* button = new QToolButton;
    button->setObjectName("aide_moreToolWindows");
    button->setAutoRaise(true);
    button->setFocusPolicy(Qt::NoFocus);
    button->setText(QString{midlineEllipsis});
    button->setToolTip(tr("More Tool Windows"));
    button->setPopupMode(QToolButton::InstantPopup);
    // No menu indicator: the button is as small as the Tool Window buttons.
    button->setStyleSheet(
        QStringLiteral("QToolButton::menu-indicator { image: none; }"));

    m_moreMenu = new QMenu(button);
    connect(m_moreMenu, &QMenu::aboutToShow, this,
            &DockingToolWindowView::fillMoreMenu);
    button->setMenu(m_moreMenu);
    if (m_bars.left != nullptr) { m_bars.left->setMoreButton(button); }
}

void DockingToolWindowView::fillMoreMenu()
{
    // Keeps the activate actions: clear() deletes only what the menu owns.
    m_moreMenu->clear();
    std::vector<QAction*> removed;
    for (const auto& [name, toolWindow] : m_entries) {
        if (!toolWindow.onBar && toolWindow.activateAction != nullptr) {
            removed.push_back(toolWindow.activateAction);
        }
    }
    std::ranges::sort(removed, [](const QAction* lhs, const QAction* rhs) {
        return lhs->text().localeAwareCompare(rhs->text()) < 0;
    });
    for (auto* action : removed) {
        m_moreMenu->addAction(action);
    }
    if (removed.empty()) {
        m_moreMenu->addAction(tr("No hidden tool windows"))->setEnabled(false);
    }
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
    connect(hideAction, &QAction::triggered, this, [this, id = id] {
        if (m_listener != nullptr) { m_listener->onUserHidesToolWindow(id); }
    });
    // A right-click on the title opens the options menu.
    dockWidget->tabWidget()->installEventFilter(this);
    dockWidget->tabWidget()->setObjectName(titleBarName(id));
    // The title stays readable: the dock area is at least as wide as it.
    dockWidget->tabWidget()->setElideMode(Qt::ElideNone);
    m_dragController->addHandle(dockWidget->tabWidget());

    m_mainWindow.addAction(activateAction);

    Entry added{.id                  = id,
                .dockWidget          = dockWidget,
                .activateAction      = activateAction,
                .hideAction          = hideAction,
                .barButton           = createBarButton(descriptor),
                .barPlace            = {},
                .onBar               = true,
                .visible             = false,
                .place               = std::nullopt,
                .pendingSize         = descriptor.initialSize(),
                .lastSize            = std::nullopt,
                .titleActions        = {},
                .optionsAction       = {},
                .helpAction          = {},
                .viewModeMenu        = {},
                .moveToMenu          = {},
                .resizeMenu          = {},
                .removeFromBarAction = {},
                .clientMenu          = {},
                .helpEnabled         = false,
                .viewMode            = ToolWindowViewMode::DockPinned};
    const auto [it, inserted] =
        m_entries.insert_or_assign(id.name(), std::move(added));
    moveBarButton(it->second,
                  ToolWindowPlace{.anchor = descriptor.defaultAnchor(),
                                  .split  = descriptor.defaultSplit()});
    createOptionsMenu(it->second);
    updateTitleBarActions(it->second);
    updateHideToolTip(it->second);
    updateBarButtonToolTip(it->second);
    // Keeps the tooltip in step with Keymap changes to the shortcut.
    connect(activateAction, &QAction::changed, this, [this, name = id.name()] {
        if (const auto found = m_entries.find(name); found != m_entries.end()) {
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
    button->setIcon(descriptor.icon());
    styleBarButton(*button, descriptor.title(), m_appearance.showNames);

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

void DockingToolWindowView::styleBarButton(QToolButton& button,
                                           const QString& title, bool showName)
{
    // Without an icon the first letter stands in for it.
    if (button.icon().isNull()) {
        button.setText(showName ? title : title.left(1));
        button.setToolButtonStyle(Qt::ToolButtonTextOnly);
        return;
    }
    button.setText(showName ? title : QString{});
    button.setToolButtonStyle(showName ? Qt::ToolButtonTextUnderIcon
                                       : Qt::ToolButtonIconOnly);
}

void DockingToolWindowView::moveBarButton(Entry& entry,
                                          ToolWindowPlace place) const
{
    if (entry.barButton == nullptr) { return; }
    m_bars.at(entry.barPlace.anchor)->removeButton(entry.barButton);
    entry.barPlace = place;
    if (entry.onBar) {
        m_bars.at(place.anchor)->addButton(entry.barButton, place.split);
    } else {
        entry.barButton->hide();
    }
}

void DockingToolWindowView::setToolWindowOnBar(const HierarchicalId& id,
                                               bool onBar)
{
    auto* toolWindow = entry(id);
    if (toolWindow == nullptr || toolWindow->onBar == onBar) { return; }
    toolWindow->onBar = onBar;
    moveBarButton(*toolWindow, toolWindow->barPlace);
}

void DockingToolWindowView::setViewMode(const HierarchicalId& id,
                                        ToolWindowViewMode mode)
{
    auto* toolWindow = entry(id);
    if (toolWindow == nullptr || toolWindow->viewMode == mode) { return; }
    toolWindow->viewMode = mode;
    if (!toolWindow->visible || !toolWindow->place.has_value()) { return; }

    // Present a shown Tool Window the new way right away.
    if (const auto size = shownSize(*toolWindow); size.has_value()) {
        toolWindow->lastSize = size;
    }
    const QScopedValueRollback movingFocus{m_movingFocus, true};
    showToolWindow(id, *toolWindow->place);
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
    auto* dockWidget = entry.dockWidget.data();
    entry.clientMenu = std::make_unique<MenuContainer>(dockWidget);

    auto* menu = new QMenu(dockWidget);
    menu->setObjectName(optionsActionName(entry.id));
    connect(menu, &QMenu::aboutToShow, this,
            [this, name = entry.id.name()] { fillOptionsMenu(name); });

    auto* options = new QAction(QString{verticalEllipsis}, dockWidget);
    options->setObjectName(optionsActionName(entry.id));
    options->setToolTip(tr("Options"));
    options->setMenu(menu);
    entry.optionsAction = options;

    entry.viewModeMenu = new QMenu(tr("View Mode"), dockWidget);
    entry.moveToMenu   = new QMenu(tr("Move To"), dockWidget);
    createResizeMenu(entry);

    auto* removeFromBar = new QAction(tr("Remove from Sidebar"), dockWidget);
    connect(removeFromBar, &QAction::triggered, this, [this, id = entry.id] {
        if (m_listener != nullptr) { m_listener->onUserRemovesFromBar(id); }
    });
    entry.removeFromBarAction = removeFromBar;

    auto* help = new QAction(tr("Help"), dockWidget);
    connect(help, &QAction::triggered, this, [this, id = entry.id] {
        if (m_listener != nullptr) { m_listener->onUserWantsHelp(id); }
    });
    entry.helpAction = help;
}

void DockingToolWindowView::fillOptionsMenu(const std::string& name)
{
    const auto it = m_entries.find(name);
    if (it == m_entries.end() || it->second.optionsAction == nullptr) {
        return;
    }
    const auto& entry = it->second;
    auto* menu        = entry.optionsAction->menu();

    // Keeps the client's and aIDE's actions: clear() deletes only the
    // separators, which the menu owns.
    menu->clear();
    if (const auto clientActions = entry.clientMenu->menu()->actions();
        !clientActions.isEmpty()) {
        menu->addActions(clientActions);
        menu->addSeparator();
    }
    fillViewModeMenu(entry);
    menu->addMenu(entry.viewModeMenu);
    fillMoveToMenu(entry);
    menu->addMenu(entry.moveToMenu);
    fillResizeMenu(entry);
    menu->addMenu(entry.resizeMenu);
    menu->addAction(entry.removeFromBarAction);
    if (entry.helpEnabled) { menu->addAction(entry.helpAction); }
}

void DockingToolWindowView::fillViewModeMenu(const Entry& entry)
{
    auto* menu = entry.viewModeMenu.data();
    // clear() deletes the actions and with them their group.
    menu->clear();
    auto* group = new QActionGroup(menu);
    for (const auto mode : allViewModes) {
        auto* action = menu->addAction(viewModeName(mode));
        action->setCheckable(true);
        action->setChecked(entry.viewMode == mode);
        action->setActionGroup(group);
        connect(action, &QAction::triggered, this, [this, id = entry.id, mode] {
            if (m_listener != nullptr) {
                m_listener->onUserChangesViewMode(id, mode);
            }
        });
    }
}

QString DockingToolWindowView::viewModeName(ToolWindowViewMode mode)
{
    switch (mode) {
    case ToolWindowViewMode::DockPinned:
        return tr("Dock Pinned");
    case ToolWindowViewMode::DockUnpinned:
        return tr("Dock Unpinned");
    case ToolWindowViewMode::Float:
        return tr("Float");
    case ToolWindowViewMode::Window:
        return tr("Window");
    }
    return {};
}

void DockingToolWindowView::createResizeMenu(Entry& entry)
{
    entry.resizeMenu = new QMenu(tr("Resize"), entry.dockWidget.data());
    const std::array stretches{
        std::pair{ToolWindowStretch::Left, tr("Stretch to Left")},
        std::pair{ToolWindowStretch::Right, tr("Stretch to Right")},
        std::pair{ToolWindowStretch::Top, tr("Stretch to Top")},
        std::pair{ToolWindowStretch::Bottom, tr("Stretch to Bottom")},
    };
    for (const auto& stretch : stretches) {
        const auto direction = stretch.first;
        auto* action         = entry.resizeMenu->addAction(stretch.second);
        // The shortcut is only shown: the Window menu's command has it.
        action->setShortcutContext(Qt::WidgetShortcut);
        connect(action, &QAction::triggered, this,
                [this, id = entry.id, direction] {
                    stretchToolWindow(id, direction);
                });
    }
}

void DockingToolWindowView::fillResizeMenu(const Entry& entry) const
{
    const auto actions = entry.resizeMenu->actions();
    for (std::size_t i = 0; i < m_stretchActions.size(); ++i) {
        const auto index = static_cast<qsizetype>(i);
        if (index >= actions.size()) { return; }
        const auto& command = m_stretchActions.at(i);
        actions.at(index)->setShortcut(command != nullptr ? command->shortcut()
                                                          : QKeySequence{});
    }
}

void DockingToolWindowView::setStretchAction(ToolWindowStretch direction,
                                             QAction* action)
{
    m_stretchActions.at(static_cast<std::size_t>(direction)) = action;
}

void DockingToolWindowView::fillMoveToMenu(const Entry& entry)
{
    auto* menu = entry.moveToMenu.data();
    menu->clear();
    for (const auto place : allPlaces) {
        if (entry.place == place) { continue; }
        auto* action = menu->addAction(placeName(place));
        connect(action, &QAction::triggered, this,
                [this, id = entry.id, place] {
                    if (m_listener != nullptr) {
                        m_listener->onUserMovesToolWindow(id, place);
                    }
                });
    }
}

QString DockingToolWindowView::placeName(ToolWindowPlace place)
{
    const bool primary = place.split == ToolWindowSplit::Primary;
    switch (place.anchor) {
    case ToolWindowAnchor::Left:
        return primary ? tr("Left Top") : tr("Left Bottom");
    case ToolWindowAnchor::Right:
        return primary ? tr("Right Top") : tr("Right Bottom");
    case ToolWindowAnchor::Bottom:
        return primary ? tr("Bottom Left") : tr("Bottom Right");
    }
    return {};
}

void DockingToolWindowView::updateTitleBarActions(const Entry& entry)
{
    if (entry.dockWidget == nullptr) { return; }
    QList<QAction*> actions;
    for (const auto& action : entry.titleActions) {
        if (action != nullptr) { actions.append(action); }
    }
    actions.append(entry.optionsAction);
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
    return toolWindow == nullptr ? nullptr : toolWindow->clientMenu.get();
}

void DockingToolWindowView::enableHelp(const HierarchicalId& id)
{
    if (auto* toolWindow = entry(id); toolWindow != nullptr) {
        toolWindow->helpEnabled = true;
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
    if (m_maximized.has_value() && m_maximized->name == id.name()) {
        m_maximized.reset();
    }

    if (auto* dockWidget = it->second.dockWidget.data();
        dockWidget != nullptr) {
        detach(it->second);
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

    if (toolWindow->place != place) { restoreMaximized(id.name()); }
    forgetSizeIfTurned(*toolWindow, place);
    takeSizeToShow(*toolWindow, place);
    if (toolWindow->place != place ||
        toolWindow->placedMode != toolWindow->viewMode) {
        placeAndWatch(*toolWindow, place);
    }
    if (toolWindow->barPlace != place) { moveBarButton(*toolWindow, place); }
    toolWindow->dockWidget->toggleView(true);
    toolWindow->dockWidget->setAsCurrentTab();
    setVisibleState(*toolWindow, true);
    if (isFloating(toolWindow->placedMode)) {
        showFloatingWindow(*toolWindow);
    } else if (toolWindow->placedMode == ToolWindowViewMode::DockUnpinned) {
        hideAutoHideSideBars();
    } else if (toolWindow->pendingSize.has_value()) {
        // An area shown again at its old size gets no resize event.
        QTimer::singleShot(0, this, [this, name = id.name()] {
            if (const auto it = m_entries.find(name); it != m_entries.end()) {
                applyPendingSize(it->second);
            }
        });
    }
}

void DockingToolWindowView::takeSizeToShow(Entry& entry, ToolWindowPlace place)
{
    if (!m_appearance.sizePerToolWindow) {
        // The Split's size, which the last Tool Window shown there left.
        if (const auto& size = m_splitSizes.at(placeIndex(place));
            size.has_value()) {
            entry.pendingSize = size;
        }
        return;
    }
    if (!entry.pendingSize.has_value()) { entry.pendingSize = entry.lastSize; }
}

void DockingToolWindowView::hideToolWindow(const HierarchicalId& id)
{
    if (auto* toolWindow = entry(id);
        toolWindow != nullptr && toolWindow->dockWidget != nullptr) {
        restoreMaximized(id.name());
        if (const auto size = shownSize(*toolWindow); size.has_value()) {
            toolWindow->lastSize = size;
            if (const auto& place = toolWindow->place; place.has_value()) {
                m_splitSizes.at(placeIndex(*place)) = size;
            }
        }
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
    // A size not applied yet is the one the user will see.
    if (toolWindow->pendingSize.has_value()) { return toolWindow->pendingSize; }
    if (m_maximized.has_value() && m_maximized->name == id.name()) {
        return m_maximized->size;
    }
    if (const auto size = shownSize(*toolWindow); size.has_value()) {
        return size;
    }
    if (!m_appearance.sizePerToolWindow) {
        if (const auto& size =
                m_splitSizes.at(placeIndex(toolWindow->barPlace));
            size.has_value()) {
            return size;
        }
    }
    return toolWindow->lastSize;
}

void DockingToolWindowView::setToolWindowSize(const HierarchicalId& id,
                                              std::optional<int> size)
{
    auto* toolWindow = entry(id);
    if (toolWindow == nullptr) { return; }
    // A size set from outside ends Maximize.
    restoreMaximized(id.name());
    toolWindow->pendingSize = size;
    toolWindow->lastSize    = size;
    if (!m_appearance.sizePerToolWindow) {
        m_splitSizes.at(placeIndex(toolWindow->barPlace)) = size;
    }
    if (size.has_value() && shownSize(*toolWindow).has_value()) {
        QTimer::singleShot(0, this, [this, name = id.name()] {
            if (const auto it = m_entries.find(name); it != m_entries.end()) {
                applyPendingSize(it->second);
            }
        });
    }
}

std::optional<int> DockingToolWindowView::shownSize(const Entry& entry)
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

void DockingToolWindowView::setAppearance(
    const core::ToolWindowAppearance& appearance)
{
    const bool relayout =
        appearance.sideBySideLeft != m_appearance.sideBySideLeft ||
        appearance.sideBySideRight != m_appearance.sideBySideRight ||
        appearance.widescreen != m_appearance.widescreen;
    if (relayout && m_maximized.has_value()) {
        restoreMaximized(m_maximized->name);
    }
    m_appearance = appearance;
    m_dragController->setAppearance(appearance);

    for (auto* bar : {m_bars.left, m_bars.right, m_bars.bottom}) {
        if (bar != nullptr) { bar->setShown(appearance.showBars); }
    }
    for (const auto& [name, toolWindow] : m_entries) {
        if (toolWindow.barButton != nullptr &&
            toolWindow.activateAction != nullptr) {
            styleBarButton(*toolWindow.barButton,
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
            if (const auto size = shownSize(toolWindow); size.has_value()) {
                toolWindow.pendingSize = size;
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
        toolWindow->optionsAction == nullptr) {
        return false;
    }
    toolWindow->optionsAction->menu()->popup(contextEvent->globalPos());
    return true;
}

void DockingToolWindowView::onDockWidgetResized(const QObject* watched)
{
    for (auto& [name, toolWindow] : m_entries) {
        if (toolWindow.dockWidget != watched) { continue; }
        if (toolWindow.visible) {
            // Kept for when the main window hides on exit, when the
            // shown size can't be read any more.
            if (const auto size = shownSize(toolWindow); size.has_value()) {
                toolWindow.lastSize = size;
            }
            if (m_listener != nullptr) {
                m_listener->onToolWindowResized(toolWindow.id);
            }
        }
        if (toolWindow.pendingSize.has_value() &&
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

void DockingToolWindowView::applyPendingSize(Entry& entry)
{
    if (!entry.pendingSize.has_value() || !entry.place.has_value() ||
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

DockingToolWindowView::Entry* DockingToolWindowView::shownEntry(
    const HierarchicalId& id)
{
    auto* toolWindow = entry(id);
    // Only docked Tool Windows sit in the dock manager's splitters.
    if (toolWindow == nullptr || !toolWindow->place.has_value() ||
        toolWindow->dockWidget == nullptr ||
        toolWindow->placedMode != ToolWindowViewMode::DockPinned ||
        !toolWindow->dockWidget->isVisible()) {
        return nullptr;
    }
    return toolWindow;
}

void DockingToolWindowView::stretchToolWindow(const HierarchicalId& id,
                                              ToolWindowStretch direction)
{
    auto* toolWindow = shownEntry(id);
    if (toolWindow == nullptr || !toolWindow->place.has_value()) { return; }
    const auto anchor      = toolWindow->place->anchor;
    const auto orientation = stretchOrientation(direction);
    const auto [splitter, index] =
        stretchSplitter(toolWindow->dockWidget->dockAreaWidget(), orientation,
                        orientation == sizeOrientation(anchor));
    if (splitter == nullptr) { return; }

    const int other          = neighbourIndex(anchor, index, splitter->count());
    const bool towardsHigher = direction == ToolWindowStretch::Right ||
                               direction == ToolWindowStretch::Bottom;
    const auto sizes = stretchedSizes(*splitter, index, other, towardsHigher);
    if (!sizes.has_value()) { return; }
    // The user's size wins over one still waiting to be applied.
    toolWindow->pendingSize.reset();
    splitter->setSizes(*sizes);
}

void DockingToolWindowView::toggleMaximized(const HierarchicalId& id)
{
    if (m_maximized.has_value()) {
        const bool same = m_maximized->name == id.name();
        restoreMaximized(m_maximized->name);
        if (same) { return; }
    }
    auto* toolWindow = shownEntry(id);
    if (toolWindow == nullptr) { return; }

    Maximized maximized{.name  = id.name(),
                        .sizes = {},
                        .size  = shownSize(*toolWindow)};
    // In every splitter up to the dock manager, the part holding the Tool
    // Window takes all the space; the others shrink to their minimum.
    QWidget* child = toolWindow->dockWidget->dockAreaWidget();
    while (child != nullptr) {
        auto* splitter = qobject_cast<QSplitter*>(child->parentWidget());
        if (splitter == nullptr) { break; }
        const int index = splitter->indexOf(child);
        if (index < 0) { break; }
        maximized.sizes.emplace_back(splitter, splitter->sizes());
        splitter->setSizes(sizesMaximizing(*splitter, index));
        child = splitter;
    }
    toolWindow->pendingSize.reset();
    m_maximized = std::move(maximized);
}

void DockingToolWindowView::restoreMaximized(const std::string& name)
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
    restoreMaximized(entry.id.name());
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
        container->setSize(entry.pendingSize.value_or(
            entry.lastSize.value_or(defaultUnpinnedSize)));
        // ADS gives every overlay its pin button, which would dock the
        // Tool Window behind the Tool Window Manager's back.
        if (auto* area = container->dockAreaWidget(); area != nullptr) {
            area->titleBar()
                ->button(ads::TitleBarButtonAutoHide)
                ->setShowInTitleBar(false);
        }
    }
    entry.pendingSize.reset();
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

    const auto size =
        entry.dockWidget->sizeHint().expandedTo(minimumFloatingSize);
    floating->resize(size);
    floating->move(m_mainWindow.geometry().center() -
                   QPoint{size.width() / 2, size.height() / 2});
    entry.pendingSize.reset();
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
