#include "toolwindowmanager.hpp"

#include <algorithm>
#include <utility>
#include <vector>

#include <QAction>
#include <QWidget>

#include <aide/aideconstants.hpp>
#include <aide/settingsinterface.hpp>

#include "settings/commonsettingskeys.hpp"
#include "toolwindowarrangement.hpp"

using aide::HierarchicalId;
using aide::ToolWindowAnchor;
using aide::ToolWindowSplit;
using aide::ToolWindowViewMode;
using aide::constants::CONSTANTS;
using aide::core::ToolWindowArrangement;
using aide::core::ToolWindowManager;
using aide::core::settings::KEYS;

ToolWindowManager::ToolWindowManager(ActionRegistryInterfacePtr actionRegistry,
                                     LoggerPtr logger, ToolWindowView* view,
                                     SettingsInterface& settings,
                                     const ShowHelpUseCase& help)
    : m_actionRegistry{std::move(actionRegistry)}
    , m_logger{std::move(logger)}
    , m_view{view}
    , m_settings{settings}
    , m_help{help}
{
    if (m_view != nullptr) {
        m_view->setListener(this);
        // Connected first, so clients' slots find the view up to date.
        connect(this, &ToolWindowManagerInterface::activeToolWindowChanged,
                this,
                [this] { m_view->setActiveToolWindow(activeToolWindow()); });
        restoreArrangement();
        restoreLayouts();
    }
}

ToolWindowManager::~ToolWindowManager()
{
    // The view belongs to the main window, which can outlive the manager.
    if (m_view != nullptr) {
        m_arrangementSave.flush();
        m_view->setListener(nullptr);
    }
}

HierarchicalId ToolWindowManager::activateActionId(const HierarchicalId& id)
{
    auto actionId = CONSTANTS().WINDOW_TOOL_WINDOWS;
    for (const auto* level : id) {
        actionId.addLevel(level);
    }
    return actionId;
}

void ToolWindowManager::restoreArrangement()
{
    const auto stored =
        m_settings.value(KEYS().UI.TOOL_WINDOWS_STATE_KEY).toByteArray();
    if (stored.isEmpty()) { return; }

    std::string error;
    const auto arrangement = ToolWindowArrangement::fromJson(stored, error);
    if (!arrangement) {
        m_logger->warn(
            "Ignoring the stored Tool Window arrangement because "
            "{}; starting with the Default arrangement",
            error);
        return;
    }
    for (const auto& [name, state] : arrangement->toolWindows) {
        m_model.remember(name, state);
    }
}

void ToolWindowManager::saveArrangement()
{
    if (m_view == nullptr) { return; }

    m_settings.setValue(KEYS().UI.TOOL_WINDOWS_STATE_KEY,
                        currentArrangement().toJson());
}

bool ToolWindowManager::registerToolWindow(
    const ToolWindowDescriptor& descriptor, ToolWindowFactory factory)
{
    if (!factory) {
        m_logger->warn(
            R"(Ignoring Tool Window "{}": it was registered without a factory)",
            descriptor.id().name());
        return false;
    }
    return add(descriptor, std::move(factory), nullptr);
}

bool ToolWindowManager::registerToolWindow(
    const ToolWindowDescriptor& descriptor, QWidget* content)
{
    if (content == nullptr) {
        m_logger->warn(
            R"(Ignoring Tool Window "{}": it was registered without content)",
            descriptor.id().name());
        return false;
    }
    if (!add(descriptor, {}, content)) {
        delete content;
        return false;
    }
    return true;
}

bool ToolWindowManager::canRegister(
    const ToolWindowDescriptor& descriptor) const
{
    const auto name = descriptor.id().name();
    if (m_view == nullptr) {
        m_logger->warn(
            R"(Ignoring Tool Window "{}": Tool Windows are off; enable )"
            R"(ApplicationConfig::Feature::ToolWindows)",
            name);
        return false;
    }
    if (m_model.contains(name)) {
        m_logger->warn(R"(Ignoring Tool Window "{}": it is already registered)",
                       name);
        return false;
    }
    return true;
}

aide::core::ToolWindowModel::State ToolWindowManager::defaultState(
    const ToolWindowDescriptor& descriptor)
{
    return ToolWindowModel::State{
        .place          = ToolWindowPlace{.anchor = descriptor.defaultAnchor(),
                                          .split  = descriptor.defaultSplit()},
        .visible        = descriptor.isInitiallyVisible(),
        .size           = descriptor.initialSize(),
        .removedFromBar = false,
        .viewMode       = ToolWindowViewMode::DockPinned};
}

bool ToolWindowManager::add(const ToolWindowDescriptor& descriptor,
                            ToolWindowFactory factory, QWidget* content)
{
    if (!canRegister(descriptor)) { return false; }

    const auto name    = descriptor.id().name();
    auto* const action = createActivateAction(descriptor);
    // cppcheck-suppress variableScope
    auto& entry =
        m_entries
            .try_emplace(name, Entry{.descriptor     = descriptor,
                                     .factory        = std::move(factory),
                                     .activateAction = action,
                                     .hasContent     = content != nullptr})
            .first->second;

    const auto initial = m_model.add(name, defaultState(descriptor));

    // A remembered place and size replace the defaults, so the view knows
    // which place the size was measured at.
    auto presented = descriptor;
    presented.setDefaultPlace(initial.place.anchor, initial.place.split);
    if (initial.size.has_value()) { presented.setInitialSize(*initial.size); }
    m_view->addToolWindow(presented, action);
    if (content != nullptr) { m_view->setContent(descriptor.id(), content); }
    if (m_help.isHelpAvailable(descriptor.helpTopic())) {
        m_view->setHelpEnabled(descriptor.id(), true);
    }
    m_view->setToolWindowPlace(descriptor.id(), initial.place);
    if (initial.viewMode != ToolWindowViewMode::DockPinned) {
        m_view->setViewMode(descriptor.id(), initial.viewMode);
    }
    if (initial.removedFromBar) {
        m_view->setToolWindowOnBar(descriptor.id(), false);
    }
    if (initial.visible) { show(entry.descriptor.id()); }
    m_arrangementSave.request();
    return true;
}

QAction* ToolWindowManager::createActivateAction(
    const ToolWindowDescriptor& descriptor)
{
    auto* action = new QAction(descriptor.title(), this);
    action->setIcon(descriptor.icon());

    const auto& id = descriptor.id();
    connect(action, &QAction::triggered, this,
            [this, id = id] { activate(id); });

    std::vector<QKeySequence> defaultShortcuts;
    if (!descriptor.defaultShortcut().isEmpty()) {
        defaultShortcuts.push_back(descriptor.defaultShortcut());
    }
    m_actionRegistry->registerAction(action, activateActionId(id),
                                     descriptor.title().toStdString(),
                                     defaultShortcuts);
    return action;
}

bool ToolWindowManager::unregisterToolWindow(const HierarchicalId& id)
{
    const auto name = id.name();
    const auto it   = m_entries.find(name);
    if (it == m_entries.end()) { return false; }

    const bool wasVisible = isVisible(id);
    const bool wasActive  = m_model.active() == name;

    m_model.setSize(name, m_view->toolWindowSize(id));
    m_model.remove(name);
    m_view->removeToolWindow(id);
    m_actionRegistry->unregisterAction(activateActionId(id));
    delete it->second.activateAction;
    m_entries.erase(it);
    m_arrangementSave.request();

    if (wasVisible) { emit toolWindowHidden(id); }
    if (wasActive) { emit activeToolWindowChanged(); }
    return true;
}

bool ToolWindowManager::isRegistered(const HierarchicalId& id) const
{
    return m_model.contains(id.name());
}

std::vector<HierarchicalId> ToolWindowManager::toolWindows() const
{
    std::vector<HierarchicalId> ids;
    for (const auto& name : m_model.ids()) {
        if (const auto id = registeredId(name)) { ids.push_back(*id); }
    }
    return ids;
}

void ToolWindowManager::activate(const HierarchicalId& id)
{
    const auto name = id.name();
    if (!m_model.contains(name)) { return; }

    // Its state kept its place, so the button goes back where it was.
    setRemovedFromBar(id, false);
    if (!isVisible(id)) {
        show(id);
    } else if (m_view->hasFocus(id)) {
        hide(id);
        return;
    }

    m_view->focusToolWindow(id);
    setActive(name);
}

void ToolWindowManager::focus(const HierarchicalId& id)
{
    if (isVisible(id) && m_view->hasFocus(id)) { return; }
    activate(id);
}

void ToolWindowManager::stretch(const HierarchicalId& id,
                                ToolWindowStretch direction)
{
    if (isVisible(id)) { m_view->stretchToolWindow(id, direction); }
}

void ToolWindowManager::toggleMaximized(const HierarchicalId& id)
{
    if (isVisible(id)) { m_view->toggleMaximized(id); }
}

void ToolWindowManager::setCommandActions(
    const ToolWindowCommandActions& actions)
{
    if (m_view != nullptr) { m_view->setCommandActions(actions); }
}

void ToolWindowManager::show(const HierarchicalId& id)
{
    auto* const toolWindow = entry(id);
    if (toolWindow == nullptr) { return; }
    const auto name  = id.name();
    const auto state = m_model.state(name);
    if (!state || state->visible) { return; }

    createContentIfNeeded(*toolWindow);

    const bool hadActive = m_model.active().has_value();
    const auto replaced  = registeredIds(m_model.show(name));
    for (const auto& other : replaced) {
        m_view->hideToolWindow(other);
    }
    m_view->showToolWindow(id, state->place);
    m_arrangementSave.request();

    for (const auto& other : replaced) {
        emit toolWindowHidden(other);
    }
    if (hadActive && !m_model.active().has_value()) {
        emit activeToolWindowChanged();
    }
    emit toolWindowShown(toolWindow->descriptor.id());
}

void ToolWindowManager::hide(const HierarchicalId& id)
{
    const auto* const toolWindow = entry(id);
    if (toolWindow == nullptr) { return; }
    const auto name = id.name();

    const bool wasActive = m_model.active() == name;
    if (!m_model.hide(name)) { return; }

    m_view->hideToolWindow(id);
    m_arrangementSave.request();
    emit toolWindowHidden(toolWindow->descriptor.id());
    if (wasActive) { emit activeToolWindowChanged(); }
}

bool ToolWindowManager::isVisible(const HierarchicalId& id) const
{
    const auto state = m_model.state(id.name());
    return state.has_value() && state->visible;
}

std::optional<HierarchicalId> ToolWindowManager::activeToolWindow() const
{
    const auto& active = m_model.active();
    if (!active) { return {}; }
    return registeredId(*active);
}

std::optional<ToolWindowAnchor> ToolWindowManager::anchor(
    const HierarchicalId& id) const
{
    const auto state = m_model.state(id.name());
    if (!state) { return {}; }
    return state->place.anchor;
}

std::optional<ToolWindowSplit> ToolWindowManager::split(
    const HierarchicalId& id) const
{
    const auto state = m_model.state(id.name());
    if (!state) { return {}; }
    return state->place.split;
}

bool ToolWindowManager::isRemovedFromBar(const HierarchicalId& id) const
{
    const auto state = m_model.state(id.name());
    return state.has_value() && state->removedFromBar;
}

std::optional<ToolWindowViewMode> ToolWindowManager::viewMode(
    const HierarchicalId& id) const
{
    const auto state = m_model.state(id.name());
    if (!state) { return {}; }
    return state->viewMode;
}

void ToolWindowManager::setViewMode(const HierarchicalId& id,
                                    ToolWindowViewMode mode)
{
    const auto state = m_model.state(id.name());
    if (!state || state->viewMode == mode) { return; }

    // Presenting it anew takes the focus out of it; give it back.
    const bool focused = state->visible && m_view->hasFocus(id);
    m_model.setViewMode(id.name(), mode);
    m_view->setViewMode(id, mode);
    if (focused) { m_view->focusToolWindow(id); }
    emit toolWindowViewModeChanged(id);
}

void ToolWindowManager::moveTo(const HierarchicalId& id,
                               ToolWindowAnchor anchor, ToolWindowSplit split)
{
    move(id, ToolWindowPlace{.anchor = anchor, .split = split});
}

void ToolWindowManager::moveTo(const HierarchicalId& id, ToolWindowPlace place)
{
    move(id, place);
}

std::optional<aide::ToolWindowPlace> ToolWindowManager::place(
    const HierarchicalId& id) const
{
    const auto state = m_model.state(id.name());
    if (!state) { return {}; }
    return state->place;
}

bool ToolWindowManager::addTitleAction(const HierarchicalId& id,
                                       QAction* action)
{
    if (action == nullptr) { return false; }
    if (entry(id) == nullptr) {
        m_logger->warn(
            R"(Ignoring a title action for Tool Window "{}": it is not )"
            R"(registered)",
            id.name());
        delete action;
        return false;
    }
    m_view->addTitleAction(id, action);
    return true;
}

aide::MenuContainerInterface* ToolWindowManager::optionsMenu(
    const HierarchicalId& id)
{
    if (entry(id) == nullptr) { return nullptr; }
    return m_view->optionsMenu(id);
}

void ToolWindowManager::refreshHelp()
{
    if (m_view == nullptr) { return; }
    for (const auto& [name, entry] : m_entries) {
        m_view->setHelpEnabled(
            entry.descriptor.id(),
            m_help.isHelpAvailable(entry.descriptor.helpTopic()));
    }
}

std::vector<aide::HelpTopicId> ToolWindowManager::helpTopics() const
{
    std::vector<HelpTopicId> topics;
    for (const auto& name : m_model.ids()) {
        const auto it = m_entries.find(name);
        if (it == m_entries.end()) {
            warnUnknown(name);
            continue;
        }
        if (const auto& topic = it->second.descriptor.helpTopic();
            !topic.isEmpty()) {
            topics.push_back(topic);
        }
    }
    return topics;
}

void ToolWindowManager::onUserHidesToolWindow(const HierarchicalId& id)
{
    hide(id);
}

void ToolWindowManager::onUserTogglesToolWindow(const HierarchicalId& id)
{
    if (isVisible(id)) {
        hide(id);
    } else {
        activate(id);
    }
}

void ToolWindowManager::onUserMovesToolWindow(const HierarchicalId& id,
                                              ToolWindowPlace place)
{
    move(id, place);
    if (isVisible(id)) {
        m_view->focusToolWindow(id);
        setActive(id.name());
    }
}

void ToolWindowManager::move(const HierarchicalId& id, ToolWindowPlace place)
{
    if (entry(id) == nullptr) { return; }
    const auto name  = id.name();
    const auto state = m_model.state(name);
    if (!state || state->place == place) { return; }

    m_model.setPlace(name, place);
    m_arrangementSave.request();
    // A hidden Tool Window goes to its new place when it is shown next;
    // only its Tool Window Bar button moves now.
    if (!state->visible) {
        m_view->setToolWindowPlace(id, place);
        emit toolWindowMoved(id);
        return;
    }

    // Visible at its new place, it replaces the one shown there.
    const bool hadActive = m_model.active().has_value();
    const bool focused   = m_view->hasFocus(id);
    const auto replaced  = registeredIds(m_model.show(name));
    for (const auto& other : replaced) {
        m_view->hideToolWindow(other);
    }
    m_view->showToolWindow(id, place);
    if (focused) { m_view->focusToolWindow(id); }

    for (const auto& other : replaced) {
        emit toolWindowHidden(other);
    }
    if (hadActive && !m_model.active().has_value()) {
        emit activeToolWindowChanged();
    }
    emit toolWindowMoved(id);
}

void ToolWindowManager::onToolWindowFocused(const HierarchicalId& id)
{
    setActive(id.name());
}

void ToolWindowManager::onToolWindowResized(const HierarchicalId& /*id*/)
{
    m_arrangementSave.request();
}

void ToolWindowManager::onUserWantsHelp(const HierarchicalId& id)
{
    if (const auto* toolWindow = entry(id); toolWindow != nullptr) {
        m_help.showHelp(toolWindow->descriptor.helpTopic());
    }
}

void ToolWindowManager::onUserRemovesFromBar(const HierarchicalId& id)
{
    if (entry(id) == nullptr) { return; }
    hide(id);
    setRemovedFromBar(id, true);
}

void ToolWindowManager::onUserChangesViewMode(const HierarchicalId& id,
                                              ToolWindowViewMode mode)
{
    setViewMode(id, mode);
}

void ToolWindowManager::onUserStretchesToolWindow(const HierarchicalId& id,
                                                  ToolWindowStretch direction)
{
    stretch(id, direction);
}

void ToolWindowManager::setRemovedFromBar(const HierarchicalId& id,
                                          bool removed)
{
    if (isRemovedFromBar(id) == removed) { return; }
    m_model.setRemovedFromBar(id.name(), removed);
    m_view->setToolWindowOnBar(id, !removed);
}

void ToolWindowManager::createContentIfNeeded(Entry& entry)
{
    if (entry.hasContent) { return; }
    entry.hasContent = true;

    auto* content = entry.factory();
    if (content == nullptr) {
        m_logger->warn(R"(The factory of Tool Window "{}" created no content)",
                       entry.descriptor.id().name());
        return;
    }
    m_view->setContent(entry.descriptor.id(), content);
}

void ToolWindowManager::setActive(const std::string& name)
{
    if (m_model.setActive(name)) { emit activeToolWindowChanged(); }
}

ToolWindowManager::Entry* ToolWindowManager::entry(const HierarchicalId& id)
{
    const auto it = m_entries.find(id.name());
    return it == m_entries.end() ? nullptr : &it->second;
}

const ToolWindowManager::Entry* ToolWindowManager::entry(
    const HierarchicalId& id) const
{
    const auto it = m_entries.find(id.name());
    return it == m_entries.end() ? nullptr : &it->second;
}

const ToolWindowManager::Entry* ToolWindowManager::registeredEntry(
    const std::string& name) const
{
    const auto it = m_entries.find(name);
    if (it == m_entries.end()) {
        warnUnknown(name);
        return nullptr;
    }
    return &it->second;
}

std::optional<HierarchicalId> ToolWindowManager::registeredId(
    const std::string& name) const
{
    const auto* const toolWindow = registeredEntry(name);
    if (toolWindow == nullptr) { return {}; }
    return toolWindow->descriptor.id();
}

std::vector<HierarchicalId> ToolWindowManager::registeredIds(
    const std::vector<std::string>& names) const
{
    std::vector<HierarchicalId> ids;
    for (const auto& name : names) {
        if (const auto id = registeredId(name)) { ids.push_back(*id); }
    }
    return ids;
}

void ToolWindowManager::warnUnknown(const std::string& name) const
{
    // The model and the entries are added and removed together.
    m_logger->warn(
        R"(Skipping Tool Window "{}": the model knows it, but it has no )"
        R"(entry; this is a bug)",
        name);
}

void ToolWindowManager::restoreLayouts()
{
    const auto stored =
        m_settings.value(KEYS().UI.TOOL_WINDOW_LAYOUTS_KEY).toByteArray();
    if (stored.isEmpty()) { return; }

    std::string error;
    auto layouts = ToolWindowLayouts::fromJson(stored, error);
    if (!layouts) {
        m_logger->warn(
            "Ignoring the stored Tool Window Layouts because {}; starting "
            "without saved layouts",
            error);
        return;
    }
    m_layouts = std::move(*layouts);
}

void ToolWindowManager::storeLayouts()
{
    m_settings.setValue(KEYS().UI.TOOL_WINDOW_LAYOUTS_KEY, m_layouts.toJson());
}

ToolWindowArrangement ToolWindowManager::currentArrangement()
{
    for (const auto& name : m_model.ids()) {
        if (const auto id = registeredId(name)) {
            m_model.setSize(name, m_view->toolWindowSize(*id));
        }
    }
    return ToolWindowArrangement{.toolWindows = m_model.knownStates()};
}

QStringList ToolWindowManager::layouts() const
{
    return m_layouts.names();
}

bool ToolWindowManager::saveLayoutAs(const QString& name)
{
    if (m_view == nullptr || !m_layouts.add(name, currentArrangement())) {
        return false;
    }
    storeLayouts();
    emit layoutsChanged();
    return true;
}

bool ToolWindowManager::applyLayout(const QString& name)
{
    if (m_view == nullptr) { return false; }
    const auto* const layout = m_layouts.find(name);
    if (layout == nullptr) { return false; }

    // A copy, as the layouts are changed below.
    const auto toolWindows = layout->toolWindows;
    applyArrangement(toolWindows);
    m_layouts.setApplied(name);
    storeLayouts();
    return true;
}

void ToolWindowManager::applyDefaultLayout()
{
    if (m_view == nullptr) { return; }
    applyArrangement({});
    m_layouts.setDefaultApplied();
    storeLayouts();
}

std::optional<QString> ToolWindowManager::appliedLayout() const
{
    return m_layouts.applied();
}

bool ToolWindowManager::isDefaultLayoutApplied() const
{
    return m_layouts.isDefaultApplied();
}

bool ToolWindowManager::renameLayout(const QString& name,
                                     const QString& newName)
{
    if (!m_layouts.rename(name, newName)) { return false; }
    storeLayouts();
    emit layoutsChanged();
    return true;
}

bool ToolWindowManager::deleteLayout(const QString& name)
{
    if (!m_layouts.remove(name)) { return false; }
    storeLayouts();
    emit layoutsChanged();
    return true;
}

void ToolWindowManager::applyArrangement(
    const std::map<std::string, ToolWindowModel::State>& target)
{
    // Unregistered IDs get the layout's state when they are registered, or
    // their defaults if the layout doesn't know them.
    for (const auto& known : m_model.knownStates()) {
        if (!m_model.contains(known.first)) { m_model.forget(known.first); }
    }
    for (const auto& [name, state] : target) {
        m_model.remember(name, state);
    }

    std::vector<std::pair<HierarchicalId, ToolWindowModel::State>> registered;
    for (const auto& name : m_model.ids()) {
        const auto* const toolWindow = registeredEntry(name);
        if (toolWindow == nullptr) { continue; }
        const auto& descriptor = toolWindow->descriptor;
        const auto it          = target.find(name);
        registered.emplace_back(
            descriptor.id(),
            it != target.end() ? it->second : defaultState(descriptor));
    }

    // Hide first, so that no Tool Window replaces one still to be placed.
    for (const auto& [id, state] : registered) {
        const auto current = m_model.state(id.name());
        if (current.has_value() && current->visible &&
            (!state.visible || current->place != state.place)) {
            hide(id);
        }
    }
    // Hidden ones first: at a shared Split size the visible one's wins.
    std::ranges::stable_partition(
        registered, [](const auto& entry) { return !entry.second.visible; });
    for (const auto& [id, state] : registered) {
        applyPlacement(id, state);
    }
    for (const auto& [id, state] : registered) {
        if (state.visible) { show(id); }
    }
}

void ToolWindowManager::applyPlacement(const HierarchicalId& id,
                                       const ToolWindowModel::State& state)
{
    // Add a new State field here: everything but the visibility, which
    // applyArrangement() handles for all Tool Windows together.
    setRemovedFromBar(id, state.removedFromBar);
    move(id, state.place);
    setViewMode(id, state.viewMode);
    m_model.setSize(id.name(), state.size);
    m_view->setToolWindowSize(id, state.size);
}
