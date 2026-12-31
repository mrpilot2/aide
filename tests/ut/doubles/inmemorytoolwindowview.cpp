#include "inmemorytoolwindowview.hpp"

#include <utility>

using aide::HierarchicalId;
using aide::ToolWindowViewMode;
using aide::core::ToolWindowPlace;
using aide::core::ToolWindowStretch;
using aide::test::InMemoryToolWindowView;

InMemoryToolWindowView::Window::Window(const ToolWindowDescriptor& descriptor)
    : id{descriptor.id()}
    , place{.anchor = descriptor.defaultAnchor(),
            .split  = descriptor.defaultSplit()}
    , size{descriptor.initialSize()}
    , options{std::make_unique<MenuContainer>(nullptr)}
{}

bool InMemoryToolWindowView::Window::isDocked() const
{
    return shown && viewMode == ToolWindowViewMode::DockPinned;
}

InMemoryToolWindowView::InMemoryToolWindowView()  = default;
InMemoryToolWindowView::~InMemoryToolWindowView() = default;

void InMemoryToolWindowView::setListener(core::ToolWindowViewListener* listener)
{
    m_listener = listener;
}

void InMemoryToolWindowView::addToolWindow(
    const ToolWindowDescriptor& descriptor, QAction* /*activateAction*/)
{
    m_windows.insert_or_assign(descriptor.id().name(), Window{descriptor});
}

void InMemoryToolWindowView::setContent(const HierarchicalId& id,
                                        QWidget* content)
{
    std::unique_ptr<QWidget> owned{content};
    if (auto* toolWindow = find(id); toolWindow != nullptr) {
        toolWindow->content = std::move(owned);
    }
}

void InMemoryToolWindowView::removeToolWindow(const HierarchicalId& id)
{
    loseFocus(id.name());
    clearMaximized(id.name());
    m_windows.erase(id.name());
}

void InMemoryToolWindowView::setToolWindowPlace(const HierarchicalId& id,
                                                ToolWindowPlace place)
{
    if (auto* toolWindow = find(id); toolWindow != nullptr) {
        present(*toolWindow, place);
    }
}

void InMemoryToolWindowView::setToolWindowOnBar(const HierarchicalId& id,
                                                bool onBar)
{
    if (auto* toolWindow = find(id); toolWindow != nullptr) {
        toolWindow->onBar = onBar;
    }
}

void InMemoryToolWindowView::setViewMode(const HierarchicalId& id,
                                         ToolWindowViewMode mode)
{
    auto* toolWindow = find(id);
    if (toolWindow == nullptr || toolWindow->viewMode == mode) { return; }
    toolWindow->viewMode = mode;
    if (toolWindow->shown) {
        clearMaximized(id.name());
        loseFocus(id.name());
    }
}

void InMemoryToolWindowView::showToolWindow(const HierarchicalId& id,
                                            ToolWindowPlace place)
{
    if (auto* toolWindow = find(id); toolWindow != nullptr) {
        present(*toolWindow, place);
        toolWindow->shown = true;
    }
}

void InMemoryToolWindowView::hideToolWindow(const HierarchicalId& id)
{
    if (auto* toolWindow = find(id); toolWindow != nullptr) {
        clearMaximized(id.name());
        loseFocus(id.name());
        toolWindow->shown = false;
    }
}

void InMemoryToolWindowView::focusToolWindow(const HierarchicalId& id)
{
    if (const auto* toolWindow = find(id);
        toolWindow != nullptr && toolWindow->shown) {
        moveFocus(id.name());
    }
}

void InMemoryToolWindowView::setActiveToolWindow(
    const std::optional<HierarchicalId>& id)
{
    m_highlighted.reset();
    if (id.has_value()) { m_highlighted = id->name(); }
}

bool InMemoryToolWindowView::hasFocus(const HierarchicalId& id) const
{
    return m_focused == id.name();
}

void InMemoryToolWindowView::addTitleAction(const HierarchicalId& id,
                                            QAction* action)
{
    std::unique_ptr<QAction> owned{action};
    if (auto* toolWindow = find(id); toolWindow != nullptr) {
        toolWindow->titleActions.push_back(std::move(owned));
    }
}

aide::MenuContainerInterface* InMemoryToolWindowView::optionsMenu(
    const HierarchicalId& id)
{
    const auto* toolWindow = find(id);
    return toolWindow == nullptr ? nullptr : toolWindow->options.get();
}

void InMemoryToolWindowView::setHelpEnabled(const HierarchicalId& id,
                                            bool enabled)
{
    if (auto* toolWindow = find(id); toolWindow != nullptr) {
        toolWindow->help = enabled;
    }
}

void InMemoryToolWindowView::setCommandActions(
    const core::ToolWindowCommandActions& actions)
{
    m_commandActions = actions;
}

std::optional<int> InMemoryToolWindowView::toolWindowSize(
    const HierarchicalId& id) const
{
    const auto it = m_windows.find(id.name());
    return it == m_windows.end() ? std::nullopt : it->second.size;
}

void InMemoryToolWindowView::setToolWindowSize(const HierarchicalId& id,
                                               std::optional<int> size)
{
    if (auto* toolWindow = find(id); toolWindow != nullptr) {
        clearMaximized(id.name());
        toolWindow->size = size;
    }
}

void InMemoryToolWindowView::setAppearance(
    const core::ToolWindowAppearance& /*appearance*/)
{
    // Bars and layout are only visible in the real view.
}

void InMemoryToolWindowView::stretchToolWindow(const HierarchicalId& id,
                                               ToolWindowStretch direction)
{
    if (auto* toolWindow = find(id);
        toolWindow != nullptr && toolWindow->isDocked()) {
        toolWindow->stretches.push_back(direction);
    }
}

void InMemoryToolWindowView::toggleMaximized(const HierarchicalId& id)
{
    const bool wasMaximized = m_maximized == id.name();
    m_maximized.reset();
    if (const auto* toolWindow = find(id);
        !wasMaximized && toolWindow != nullptr && toolWindow->isDocked()) {
        m_maximized = id.name();
    }
}

void InMemoryToolWindowView::userClicksBarButton(const HierarchicalId& id) const
{
    if (m_listener != nullptr) { m_listener->onUserTogglesToolWindow(id); }
}

void InMemoryToolWindowView::userDropsAt(const HierarchicalId& id,
                                         ToolWindowPlace place) const
{
    if (m_listener != nullptr) { m_listener->onUserMovesToolWindow(id, place); }
}

void InMemoryToolWindowView::userRemovesFromBar(const HierarchicalId& id) const
{
    if (m_listener != nullptr) { m_listener->onUserRemovesFromBar(id); }
}

void InMemoryToolWindowView::userStretches(const HierarchicalId& id,
                                           ToolWindowStretch direction) const
{
    if (m_listener != nullptr) {
        m_listener->onUserStretchesToolWindow(id, direction);
    }
}

void InMemoryToolWindowView::userResizes(const HierarchicalId& id, int size)
{
    setToolWindowSize(id, size);
    if (m_listener != nullptr) { m_listener->onToolWindowResized(id); }
}

void InMemoryToolWindowView::userFocuses(const HierarchicalId& id)
{
    focusToolWindow(id);
}

void InMemoryToolWindowView::userFocusesCentralArea()
{
    moveFocus({});
}

bool InMemoryToolWindowView::isShown(const HierarchicalId& id) const
{
    return window(id).shown;
}

ToolWindowPlace InMemoryToolWindowView::placeOf(const HierarchicalId& id) const
{
    return window(id).place;
}

bool InMemoryToolWindowView::isOnBar(const HierarchicalId& id) const
{
    return window(id).onBar;
}

ToolWindowViewMode InMemoryToolWindowView::viewModeOf(
    const HierarchicalId& id) const
{
    return window(id).viewMode;
}

QWidget* InMemoryToolWindowView::contentOf(const HierarchicalId& id) const
{
    return window(id).content.get();
}

bool InMemoryToolWindowView::offersHelp(const HierarchicalId& id) const
{
    return window(id).help;
}

bool InMemoryToolWindowView::isMaximized(const HierarchicalId& id) const
{
    return m_maximized == id.name();
}

std::vector<ToolWindowStretch> InMemoryToolWindowView::stretchesOf(
    const HierarchicalId& id) const
{
    return window(id).stretches;
}

bool InMemoryToolWindowView::isHighlighted(const HierarchicalId& id) const
{
    return m_highlighted == id.name();
}

const aide::core::ToolWindowCommandActions&
InMemoryToolWindowView::commandActions() const
{
    return m_commandActions;
}

InMemoryToolWindowView::Window* InMemoryToolWindowView::find(
    const HierarchicalId& id)
{
    const auto it = m_windows.find(id.name());
    return it == m_windows.end() ? nullptr : &it->second;
}

const InMemoryToolWindowView::Window& InMemoryToolWindowView::window(
    const HierarchicalId& id) const
{
    // Throws for an unknown ID, which fails the test asking for it.
    return m_windows.at(id.name());
}

void InMemoryToolWindowView::present(Window& window, ToolWindowPlace place)
{
    if (window.place == place) { return; }
    clearMaximized(window.id.name());
    // A width is no height: the size is only kept along the same edge.
    const bool wasBottom = window.place.anchor == ToolWindowAnchor::Bottom;
    const bool isBottom  = place.anchor == ToolWindowAnchor::Bottom;
    if (wasBottom != isBottom) { window.size.reset(); }
    window.place = place;
    if (window.shown) { loseFocus(window.id.name()); }
}

void InMemoryToolWindowView::moveFocus(const std::optional<std::string>& target)
{
    if (m_focused == target) { return; }
    const auto left = m_focused;
    m_focused       = target;
    if (m_listener == nullptr) { return; }

    // Copies of the IDs, as the listener may remove the Tool Window.
    if (target.has_value()) {
        const auto id = m_windows.at(*target).id;
        m_listener->onToolWindowFocused(id);
    }
    if (!left.has_value()) { return; }
    if (const auto it = m_windows.find(*left);
        it != m_windows.end() && it->second.shown &&
        it->second.viewMode == ToolWindowViewMode::DockUnpinned) {
        const auto id = it->second.id;
        m_listener->onUserHidesToolWindow(id);
    }
}

void InMemoryToolWindowView::loseFocus(const std::string& name)
{
    // The view moves the focus itself here, which isn't reported.
    if (m_focused == name) { m_focused.reset(); }
}

void InMemoryToolWindowView::clearMaximized(const std::string& name)
{
    if (m_maximized == name) { m_maximized.reset(); }
}
