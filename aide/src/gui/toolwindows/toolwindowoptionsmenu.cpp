#include "toolwindowoptionsmenu.hpp"

#include <utility>

#include <QAction>
#include <QActionGroup>
#include <QMenu>
#include <QPoint>
#include <QWidget>

#include "toolwindows/toolwindowlabels.hpp"

using aide::ToolWindowViewMode;
using aide::gui::ToolWindowOptionsMenu;

namespace labels = aide::core::toolwindowlabels;

namespace
{
    constexpr char16_t verticalEllipsis{u'⋮'};

    QString optionsName(const aide::HierarchicalId& id)
    {
        return QStringLiteral("aide_toolWindowOptions/%1")
            .arg(QString::fromStdString(id.name()));
    }
} // namespace

ToolWindowOptionsMenu::ToolWindowOptionsMenu(const HierarchicalId& id,
                                             QWidget& owner, Handlers handlers)
    : m_handlers{std::move(handlers)}
    , m_clientMenu{std::make_unique<MenuContainer>(&owner)}
{
    auto* menu = new QMenu(&owner);
    menu->setObjectName(optionsName(id));
    connect(menu, &QMenu::aboutToShow, this, &ToolWindowOptionsMenu::fill);

    m_action = new QAction(QString{verticalEllipsis}, &owner);
    m_action->setObjectName(optionsName(id));
    m_action->setToolTip(tr("Options"));
    m_action->setMenu(menu);

    m_viewModeMenu = new QMenu(tr("View Mode"), &owner);
    m_moveToMenu   = new QMenu(tr("Move To"), &owner);
    createResizeMenu(owner);

    m_removeFromBar = new QAction(tr("Remove from Sidebar"), &owner);
    connect(m_removeFromBar, &QAction::triggered, this,
            [this] { m_handlers.removeFromBar(); });

    m_help = new QAction(tr("Help"), &owner);
    connect(m_help, &QAction::triggered, this, [this] { m_handlers.help(); });
}

ToolWindowOptionsMenu::~ToolWindowOptionsMenu() = default;

QAction* ToolWindowOptionsMenu::action() const
{
    return m_action;
}

aide::MenuContainerInterface* ToolWindowOptionsMenu::clientMenu() const
{
    return m_clientMenu.get();
}

void ToolWindowOptionsMenu::enableHelp()
{
    m_helpEnabled = true;
}

void ToolWindowOptionsMenu::popup(const QPoint& globalPos) const
{
    if (m_action != nullptr && m_action->menu() != nullptr) {
        m_action->menu()->popup(globalPos);
    }
}

void ToolWindowOptionsMenu::fill()
{
    if (m_action == nullptr) { return; }
    auto* menu       = m_action->menu();
    const auto state = m_handlers.state();

    // Keeps the client's and aIDE's actions: clear() deletes only the
    // separators, which the menu owns.
    menu->clear();
    if (const auto clientActions = m_clientMenu->menu()->actions();
        !clientActions.isEmpty()) {
        menu->addActions(clientActions);
        menu->addSeparator();
    }
    fillViewModeMenu(state);
    menu->addMenu(m_viewModeMenu);
    fillMoveToMenu(state);
    menu->addMenu(m_moveToMenu);
    fillResizeMenu(state);
    menu->addMenu(m_resizeMenu);
    menu->addAction(m_removeFromBar);
    if (m_helpEnabled) { menu->addAction(m_help); }
}

void ToolWindowOptionsMenu::fillViewModeMenu(const State& state)
{
    // clear() deletes the actions and with them their group.
    m_viewModeMenu->clear();
    auto* group = new QActionGroup(m_viewModeMenu);
    for (const auto& label : labels::VIEW_MODES) {
        const auto mode = label.mode;
        auto* action    = m_viewModeMenu->addAction(labels::viewModeName(mode));
        action->setCheckable(true);
        action->setChecked(state.viewMode == mode);
        action->setActionGroup(group);
        connect(action, &QAction::triggered, this,
                [this, mode] { m_handlers.changeViewMode(mode); });
    }
}

void ToolWindowOptionsMenu::fillMoveToMenu(const State& state)
{
    m_moveToMenu->clear();
    for (const auto& label : labels::PLACES) {
        const auto place = label.place;
        if (state.place == place) { continue; }
        auto* action = m_moveToMenu->addAction(labels::placeName(place));
        connect(action, &QAction::triggered, this,
                [this, place] { m_handlers.moveTo(place); });
    }
}

void ToolWindowOptionsMenu::createResizeMenu(QWidget& owner)
{
    m_resizeMenu = new QMenu(tr("Resize"), &owner);
    for (const auto& label : labels::STRETCHES) {
        const auto direction = label.direction;
        auto* action = m_resizeMenu->addAction(labels::stretchName(direction));
        // The shortcut is only shown: the Window menu's command has it.
        action->setShortcutContext(Qt::WidgetShortcut);
        connect(action, &QAction::triggered, this,
                [this, direction] { m_handlers.stretch(direction); });
    }
}

void ToolWindowOptionsMenu::fillResizeMenu(const State& state) const
{
    const auto actions = m_resizeMenu->actions();
    for (std::size_t i = 0; i < state.stretchShortcuts.size(); ++i) {
        const auto index = static_cast<qsizetype>(i);
        if (index >= actions.size()) { return; }
        actions.at(index)->setShortcut(state.stretchShortcuts.at(i));
    }
}
