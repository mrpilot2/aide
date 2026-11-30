#include "toolwindowcommands.hpp"

#include <algorithm>
#include <array>
#include <tuple>
#include <utility>

#include <QAction>
#include <QActionGroup>
#include <QMenu>

#include <aide/aideconstants.hpp>
#include <aide/menucontainerinterface.hpp>

#include "toolwindowmanager.hpp"

using aide::HierarchicalId;
using aide::ToolWindowAnchor;
using aide::ToolWindowSplit;
using aide::ToolWindowViewMode;
using aide::constants::CONSTANTS;
using aide::core::ToolWindowCommands;
using aide::core::ToolWindowPlace;
using aide::core::ToolWindowStretch;

namespace
{
    bool isSide(ToolWindowAnchor anchor)
    {
        return anchor != ToolWindowAnchor::Bottom;
    }

    bool isBottom(ToolWindowAnchor anchor)
    {
        return anchor == ToolWindowAnchor::Bottom;
    }

    bool isAny(ToolWindowAnchor /*anchor*/)
    {
        return true;
    }
} // namespace

ToolWindowCommands::ToolWindowCommands(
    ActionRegistryInterfacePtr actionRegistry,
    ToolWindowManagerInterface& manager, ToolWindowView& view)
    : m_actionRegistry{std::move(actionRegistry)}
    , m_manager{manager}
    , m_view{view}
{
    // The main window created both menus; createMenu() returns them.
    auto* active =
        m_actionRegistry->createMenu(CONSTANTS().WINDOW_ACTIVE_TOOL_WINDOW)
            ->menu();
    createActiveToolWindowCommands(active);
    // Unregistering a hidden Tool Window emits nothing, so the menu checks
    // its commands again before it opens.
    connect(active, &QMenu::aboutToShow, this,
            &ToolWindowCommands::updateEnabledState);

    auto* toolWindows =
        m_actionRegistry->createMenu(CONSTANTS().WINDOW_TOOL_WINDOWS)->menu();
    connect(toolWindows, &QMenu::aboutToShow, this,
            [this, toolWindows] { fillToolWindowsMenu(toolWindows); });

    connect(&m_manager, &ToolWindowManagerInterface::activeToolWindowChanged,
            this, &ToolWindowCommands::onActiveToolWindowChanged);
    connect(&m_manager, &ToolWindowManagerInterface::toolWindowShown, this,
            &ToolWindowCommands::updateEnabledState);
    connect(&m_manager, &ToolWindowManagerInterface::toolWindowHidden, this,
            &ToolWindowCommands::updateEnabledState);
    connect(&m_manager, &ToolWindowManagerInterface::toolWindowMoved, this,
            &ToolWindowCommands::updateEnabledState);
    connect(&m_manager, &ToolWindowManagerInterface::toolWindowViewModeChanged,
            this, &ToolWindowCommands::updateEnabledState);

    m_view.setHideActiveToolWindowAction(m_hideActive);
    for (const auto& command : m_stretch) {
        m_view.setStretchAction(command.direction, command.action);
    }
    updateEnabledState();
}

ToolWindowCommands::~ToolWindowCommands()
{
    // The view belongs to the main window, which can outlive the commands.
    m_view.setHideActiveToolWindowAction(nullptr);
    for (const auto& command : m_stretch) {
        m_view.setStretchAction(command.direction, nullptr);
    }
}

QAction* ToolWindowCommands::addCommand(
    QMenu* menu, const QString& text, const HierarchicalId& id,
    const std::vector<QKeySequence>& shortcuts,
    const std::function<void()>& run)
{
    auto* action = new QAction(text, this);
    connect(action, &QAction::triggered, this, run);
    menu->addAction(action);
    m_actionRegistry->registerAction(action, id, text.toStdString(), shortcuts);
    return action;
}

void ToolWindowCommands::createActiveToolWindowCommands(QMenu* menu)
{
    const auto& ids = CONSTANTS();
    m_hideActive    = addCommand(
        menu, tr("Hide Active Tool Window"), ids.ACTIVE_TOOL_WINDOW_HIDE,
        {QKeySequence(Qt::SHIFT | Qt::Key_Escape)}, [this] {
            if (const auto active = m_manager.activeToolWindow()) {
                m_manager.hide(*active);
            }
        });
    m_hideSide   = addCommand(menu, tr("Hide Side Tool Windows"),
                              ids.ACTIVE_TOOL_WINDOW_HIDE_SIDE, {},
                              [this] { hideVisible(isSide); });
    m_hideBottom = addCommand(menu, tr("Hide Bottom Tool Windows"),
                              ids.ACTIVE_TOOL_WINDOW_HIDE_BOTTOM, {},
                              [this] { hideVisible(isBottom); });
    m_hideAll    = addCommand(menu, tr("Hide All Windows"),
                              ids.ACTIVE_TOOL_WINDOW_HIDE_ALL,
                              {QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F12)},
                              [this] { hideVisible(isAny); });
    m_jumpToLast = addCommand(menu, tr("Jump to Last Tool Window"),
                              ids.ACTIVE_TOOL_WINDOW_JUMP_TO_LAST,
                              {QKeySequence(Qt::Key_F12)},
                              [this] { jumpToLastToolWindow(); });
    m_maximize   = addCommand(
        menu, tr("Maximize Tool Window"), ids.ACTIVE_TOOL_WINDOW_MAXIMIZE,
        {QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Apostrophe)}, [this] {
            if (const auto active = m_manager.activeToolWindow()) {
                m_view.toggleMaximized(*active);
            }
        });
    createViewModeCommands(menu);
    createMoveToCommands(menu);
    createResizeCommands(menu);
}

void ToolWindowCommands::createViewModeCommands(QMenu* menu)
{
    const auto& ids = CONSTANTS();
    auto* viewMode =
        m_actionRegistry->createMenu(ids.ACTIVE_TOOL_WINDOW_VIEW_MODE, menu)
            ->menu();
    viewMode->setTitle(tr("View Mode"));
    menu->addMenu(viewMode);

    // The order of the options menu's View Mode.
    const std::array modes{
        std::tuple{ToolWindowViewMode::DockPinned, tr("Dock Pinned"),
                   &ids.ACTIVE_TOOL_WINDOW_VIEW_MODE_DOCK_PINNED},
        std::tuple{ToolWindowViewMode::DockUnpinned, tr("Dock Unpinned"),
                   &ids.ACTIVE_TOOL_WINDOW_VIEW_MODE_DOCK_UNPINNED},
        std::tuple{ToolWindowViewMode::Float, tr("Float"),
                   &ids.ACTIVE_TOOL_WINDOW_VIEW_MODE_FLOAT},
        std::tuple{ToolWindowViewMode::Window, tr("Window"),
                   &ids.ACTIVE_TOOL_WINDOW_VIEW_MODE_WINDOW},
    };
    auto* group = new QActionGroup(this);
    for (const auto& [mode, text, id] : modes) {
        const ToolWindowViewMode chosen{mode};
        auto* action = addCommand(viewMode, text, *id, {}, [this, chosen] {
            if (const auto active = m_manager.activeToolWindow()) {
                m_manager.setViewMode(*active, chosen);
            }
        });
        action->setCheckable(true);
        action->setActionGroup(group);
        m_viewMode.push_back(ViewModeCommand{.mode = chosen, .action = action});
    }
    // Without an Active Tool Window no mode is checked.
    group->setExclusionPolicy(QActionGroup::ExclusionPolicy::ExclusiveOptional);
}

void ToolWindowCommands::createMoveToCommands(QMenu* menu)
{
    const auto& ids = CONSTANTS();
    auto* moveTo =
        m_actionRegistry->createMenu(ids.ACTIVE_TOOL_WINDOW_MOVE_TO, menu)
            ->menu();
    moveTo->setTitle(tr("Move To"));
    menu->addMenu(moveTo);

    // Move To lists the places in the order of the options menu's Move To.
    const std::array places{
        std::tuple{ToolWindowAnchor::Left, ToolWindowSplit::Primary,
                   tr("Left Top"), &ids.ACTIVE_TOOL_WINDOW_MOVE_TO_LEFT_TOP},
        std::tuple{ToolWindowAnchor::Left, ToolWindowSplit::Secondary,
                   tr("Left Bottom"),
                   &ids.ACTIVE_TOOL_WINDOW_MOVE_TO_LEFT_BOTTOM},
        std::tuple{ToolWindowAnchor::Right, ToolWindowSplit::Primary,
                   tr("Right Top"), &ids.ACTIVE_TOOL_WINDOW_MOVE_TO_RIGHT_TOP},
        std::tuple{ToolWindowAnchor::Right, ToolWindowSplit::Secondary,
                   tr("Right Bottom"),
                   &ids.ACTIVE_TOOL_WINDOW_MOVE_TO_RIGHT_BOTTOM},
        std::tuple{ToolWindowAnchor::Bottom, ToolWindowSplit::Primary,
                   tr("Bottom Left"),
                   &ids.ACTIVE_TOOL_WINDOW_MOVE_TO_BOTTOM_LEFT},
        std::tuple{ToolWindowAnchor::Bottom, ToolWindowSplit::Secondary,
                   tr("Bottom Right"),
                   &ids.ACTIVE_TOOL_WINDOW_MOVE_TO_BOTTOM_RIGHT},
    };
    for (const auto& [anchor, split, text, id] : places) {
        const ToolWindowPlace place{.anchor = anchor, .split = split};
        m_moveTo.push_back(MoveToCommand{
            .place  = place,
            .action = addCommand(moveTo, text, *id, {}, [this, place] {
                moveActiveToolWindow(place);
            })});
    }
}

void ToolWindowCommands::createResizeCommands(QMenu* menu)
{
    const auto& ids = CONSTANTS();
    auto* resize =
        m_actionRegistry->createMenu(ids.ACTIVE_TOOL_WINDOW_RESIZE, menu)
            ->menu();
    resize->setTitle(tr("Resize"));
    menu->addMenu(resize);

    struct Stretch
    {
        ToolWindowStretch direction;
        QString text;
        const HierarchicalId* id;
        Qt::Key key;
    };
    const std::array stretches{
        Stretch{.direction = ToolWindowStretch::Left,
                .text      = tr("Stretch to Left"),
                .id        = &ids.ACTIVE_TOOL_WINDOW_STRETCH_LEFT,
                .key       = Qt::Key_Left},
        Stretch{.direction = ToolWindowStretch::Right,
                .text      = tr("Stretch to Right"),
                .id        = &ids.ACTIVE_TOOL_WINDOW_STRETCH_RIGHT,
                .key       = Qt::Key_Right},
        Stretch{.direction = ToolWindowStretch::Top,
                .text      = tr("Stretch to Top"),
                .id        = &ids.ACTIVE_TOOL_WINDOW_STRETCH_TOP,
                .key       = Qt::Key_Up},
        Stretch{.direction = ToolWindowStretch::Bottom,
                .text      = tr("Stretch to Bottom"),
                .id        = &ids.ACTIVE_TOOL_WINDOW_STRETCH_BOTTOM,
                .key       = Qt::Key_Down},
    };
    for (const auto& stretch : stretches) {
        const auto direction = stretch.direction;
        auto* action         = addCommand(
            resize, stretch.text, *stretch.id,
            {QKeySequence(Qt::CTRL | Qt::SHIFT | stretch.key)},
            [this, direction] { stretchActiveToolWindow(direction); });
        m_stretch.push_back(
            StretchCommand{.direction = direction, .action = action});
    }
}

void ToolWindowCommands::hideVisible(
    const std::function<bool(ToolWindowAnchor)>& where)
{
    for (const auto& id : m_manager.toolWindows()) {
        if (!m_manager.isVisible(id)) { continue; }
        if (const auto anchor = m_manager.anchor(id);
            anchor && where(*anchor)) {
            m_manager.hide(id);
        }
    }
}

bool ToolWindowCommands::anyVisible(
    const std::function<bool(ToolWindowAnchor)>& where) const
{
    return std::ranges::any_of(m_manager.toolWindows(),
                               [this, &where](const HierarchicalId& id) {
                                   const auto anchor = m_manager.anchor(id);
                                   return m_manager.isVisible(id) &&
                                          anchor.has_value() && where(*anchor);
                               });
}

void ToolWindowCommands::jumpToLastToolWindow()
{
    const auto last = lastToolWindow();
    if (!last) { return; }
    // Activating a focused Tool Window would hide it; jumping keeps it.
    if (m_manager.isVisible(*last) && m_view.hasFocus(*last)) { return; }
    m_manager.activate(*last);
}

void ToolWindowCommands::moveActiveToolWindow(ToolWindowPlace place)
{
    if (const auto active = m_manager.activeToolWindow()) {
        m_manager.moveTo(*active, place.anchor, place.split);
    }
}

void ToolWindowCommands::stretchActiveToolWindow(ToolWindowStretch direction)
{
    if (const auto active = m_manager.activeToolWindow()) {
        m_view.stretchToolWindow(*active, direction);
    }
}

std::optional<HierarchicalId> ToolWindowCommands::lastToolWindow() const
{
    if (!m_lastToolWindow) { return {}; }
    for (const auto& id : m_manager.toolWindows()) {
        if (id.name() == *m_lastToolWindow) { return id; }
    }
    return {};
}

std::optional<ToolWindowPlace> ToolWindowCommands::activePlace() const
{
    const auto active = m_manager.activeToolWindow();
    if (!active) { return {}; }
    const auto anchor = m_manager.anchor(*active);
    const auto split  = m_manager.split(*active);
    if (!anchor || !split) { return {}; }
    return ToolWindowPlace{.anchor = *anchor, .split = *split};
}

void ToolWindowCommands::onActiveToolWindowChanged()
{
    if (const auto active = m_manager.activeToolWindow()) {
        m_lastToolWindow = active->name();
    }
    updateEnabledState();
}

void ToolWindowCommands::updateEnabledState()
{
    const auto place = activePlace();
    m_hideActive->setEnabled(place.has_value());
    m_hideSide->setEnabled(anyVisible(isSide));
    m_hideBottom->setEnabled(anyVisible(isBottom));
    m_hideAll->setEnabled(anyVisible(isAny));
    m_jumpToLast->setEnabled(lastToolWindow().has_value());
    m_maximize->setEnabled(place.has_value());
    for (const auto& command : m_moveTo) {
        command.action->setEnabled(place.has_value() &&
                                   *place != command.place);
    }
    const auto active = m_manager.activeToolWindow();
    const auto mode   = active ? m_manager.viewMode(*active)
                               : std::optional<ToolWindowViewMode>{};
    for (const auto& command : m_viewMode) {
        command.action->setEnabled(mode.has_value());
        command.action->setChecked(mode == command.mode);
    }
    for (const auto& command : m_stretch) {
        command.action->setEnabled(place.has_value());
    }
}

void ToolWindowCommands::fillToolWindowsMenu(QMenu* menu) const
{
    // The activate actions belong to the Tool Window Manager, so clear()
    // only takes them out of the menu.
    menu->clear();
    for (const auto& id : m_manager.toolWindows()) {
        const auto action =
            m_actionRegistry->action(ToolWindowManager::activateActionId(id));
        if (action.has_value() && *action != nullptr) {
            menu->addAction(*action);
        }
    }
}
