#include "plugincontributions.hpp"

#include <ranges>
#include <utility>

#include <QAction>
#include <QKeySequence>
#include <QMenu>
#include <QThread>
#include <QWidget>

#include <aide/actionregistryinterface.hpp>
#include <aide/menucontainerinterface.hpp>
#include <aide/toolwindowmanagerinterface.hpp>

using aide::HierarchicalId;
using aide::MenuContainerInterface;
using aide::MenuEntryHandle;
using aide::core::PluginContributions;

namespace
{
    // Deletes what a refused call should have taken over. Not later if
    // possible, because its destructor may use the plugin.
    void discard(QObject* object)
    {
        if (object == nullptr) { return; }
        if (object->thread() == QThread::currentThread()) {
            delete object;
        } else {
            object->deleteLater();
        }
    }
} // namespace

PluginContributions::PluginContributions(
    const ContributionGate& gate, ActionRegistryInterface& actionRegistry,
    ToolWindowManagerInterface& toolWindowManager)
    : m_gate{gate}
    , m_actionRegistry{actionRegistry}
    , m_toolWindowManager{toolWindowManager}
{}

void PluginContributions::removeAll()
{
    for (const auto entry : std::views::reverse(m_menuEntries)) {
        m_actionRegistry.removeFromMenu(entry);
    }
    for (const auto& id : std::views::reverse(m_toolWindows)) {
        m_toolWindowManager.unregisterToolWindow(id);
    }
    // The Tool Windows may destroy these only once the event loop runs, but
    // they can need the plugin object.
    for (const auto& object : m_inToolWindows) {
        delete object.data();
    }
    for (const auto& id : std::views::reverse(m_actions)) {
        m_actionRegistry.unregisterAction(id);
    }

    m_menuEntries.clear();
    m_toolWindows.clear();
    m_inToolWindows.clear();
    m_actions.clear();
}

void PluginContributions::registerAction(QAction* action,
                                         const HierarchicalId& uniqueId)
{
    registerAction(action, uniqueId, "", {});
}

void PluginContributions::registerAction(QAction* action,
                                         const HierarchicalId& uniqueId,
                                         std::string description)
{
    registerAction(action, uniqueId, std::move(description), {});
}

void PluginContributions::registerAction(
    QAction* action, const HierarchicalId& uniqueId,
    const std::vector<QKeySequence>& defaultKeySequences)
{
    registerAction(action, uniqueId, "", defaultKeySequences);
}

void PluginContributions::registerAction(
    QAction* action, const HierarchicalId& uniqueId, std::string description,
    const std::vector<QKeySequence>& defaultKeySequences)
{
    if (!m_gate.canContribute(uniqueId)) { return; }
    // The registry refuses an ID that is in use.
    const bool isNew = !m_actionRegistry.actions().contains(uniqueId);
    m_actionRegistry.registerAction(action, uniqueId, std::move(description),
                                    defaultKeySequences);
    if (isNew) { m_actions.push_back(uniqueId); }
}

void PluginContributions::unregisterAction(const HierarchicalId& uniqueId)
{
    if (!m_gate.canRemove() || !m_gate.isOwn(uniqueId)) { return; }
    m_actionRegistry.unregisterAction(uniqueId);
    std::erase(m_actions, uniqueId);
}

MenuEntryHandle PluginContributions::addActionToMenu(
    const HierarchicalId& menuId, const HierarchicalId& actionId,
    const std::optional<HierarchicalId>& before)
{
    if (!m_gate.canContribute()) { return {}; }
    return remember(m_actionRegistry.addActionToMenu(menuId, actionId, before));
}

MenuEntryHandle PluginContributions::addSeparatorToMenu(
    const HierarchicalId& menuId, const std::optional<HierarchicalId>& before)
{
    if (!m_gate.canContribute()) { return {}; }
    return remember(m_actionRegistry.addSeparatorToMenu(menuId, before));
}

MenuEntryHandle PluginContributions::addSubmenu(
    const HierarchicalId& menuId, const HierarchicalId& submenuId,
    const QString& title, const std::optional<HierarchicalId>& before)
{
    if (!m_gate.canContribute(submenuId)) { return {}; }
    return remember(
        m_actionRegistry.addSubmenu(menuId, submenuId, title, before));
}

void PluginContributions::removeFromMenu(MenuEntryHandle handle)
{
    if (!m_gate.canRemove()) { return; }
    if (std::erase(m_menuEntries, handle) > 0) {
        m_actionRegistry.removeFromMenu(handle);
    }
}

bool PluginContributions::registerToolWindow(
    const ToolWindowDescriptor& descriptor, ToolWindowFactory factory)
{
    if (!m_gate.canContribute(descriptor.id())) { return false; }
    // An empty factory is for the Tool Window Manager to refuse.
    if (factory) {
        factory = [this, create = std::move(factory)] {
            auto* content = create();
            watch(content);
            return content;
        };
    }
    return remember(descriptor.id(), [&] {
        return m_toolWindowManager.registerToolWindow(descriptor,
                                                      std::move(factory));
    });
}

bool PluginContributions::registerToolWindow(
    const ToolWindowDescriptor& descriptor, QWidget* content)
{
    if (!m_gate.canContribute(descriptor.id())) {
        discard(content);
        return false;
    }
    watch(content);
    return remember(descriptor.id(), [&] {
        return m_toolWindowManager.registerToolWindow(descriptor, content);
    });
}

bool PluginContributions::unregisterToolWindow(const HierarchicalId& id)
{
    if (!m_gate.canRemove() || !m_gate.isOwn(id)) { return false; }
    std::erase(m_toolWindows, id);
    return m_toolWindowManager.unregisterToolWindow(id);
}

bool PluginContributions::isRegistered(const HierarchicalId& id) const
{
    return m_gate.isOnGuiThread() && m_toolWindowManager.isRegistered(id);
}

void PluginContributions::activate(const HierarchicalId& id)
{
    if (m_gate.canContribute(id)) { m_toolWindowManager.activate(id); }
}

void PluginContributions::show(const HierarchicalId& id)
{
    if (m_gate.canContribute(id)) { m_toolWindowManager.show(id); }
}

void PluginContributions::hide(const HierarchicalId& id)
{
    if (m_gate.canContribute(id)) { m_toolWindowManager.hide(id); }
}

bool PluginContributions::isVisible(const HierarchicalId& id) const
{
    return m_gate.isOnGuiThread() && m_toolWindowManager.isVisible(id);
}

bool PluginContributions::addTitleAction(const HierarchicalId& id,
                                         QAction* action)
{
    if (!m_gate.canContribute(id)) {
        discard(action);
        return false;
    }
    const bool added = m_toolWindowManager.addTitleAction(id, action);
    if (added) { watch(action); }
    return added;
}

MenuContainerInterface* PluginContributions::optionsMenu(
    const HierarchicalId& id)
{
    if (!m_gate.canContribute(id)) { return nullptr; }
    auto* container = m_toolWindowManager.optionsMenu(id);
    // With what the plugin adds to it.
    if (container != nullptr) { watch(container->menu()); }
    return container;
}

MenuEntryHandle PluginContributions::remember(MenuEntryHandle entry)
{
    if (entry != MenuEntryHandle{}) { m_menuEntries.push_back(entry); }
    return entry;
}

bool PluginContributions::remember(const HierarchicalId& toolWindow,
                                   const std::function<bool()>& add)
{
    // The Tool Window Manager refuses an ID that is in use.
    if (m_toolWindowManager.isRegistered(toolWindow)) { return add(); }

    // Before adding it: that can run the factory, which may throw and leave
    // the Tool Window behind.
    m_toolWindows.push_back(toolWindow);
    if (add()) { return true; }
    std::erase(m_toolWindows, toolWindow);
    return false;
}

void PluginContributions::watch(QObject* object)
{
    std::erase_if(m_inToolWindows, [object](const auto& watched) {
        return watched.isNull() || watched == object;
    });
    m_inToolWindows.emplace_back(object);
}
