#include "plugincontributions.hpp"

#include <ranges>
#include <utility>

#include <QAction>
#include <QKeySequence>
#include <QThread>

#include <aide/actionregistryinterface.hpp>
#include <aide/toolwindowmanagerinterface.hpp>
#include <string_view>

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
    const char* pluginId, ActionRegistryInterface& actionRegistry,
    ToolWindowManagerInterface& toolWindowManager, LoggerPtr logger)
    : m_pluginId{pluginId}
    , m_actionRegistry{actionRegistry}
    , m_toolWindowManager{toolWindowManager}
    , m_logger{std::move(logger)}
    , m_guiThread{QThread::currentThread()}
{}

void PluginContributions::removeAll()
{
    // First, so that plugin code that runs meanwhile, such as the destructor of
    // a Tool Window's content, changes nothing here.
    m_open = false;

    for (const auto entry : std::views::reverse(m_menuEntries)) {
        m_actionRegistry.removeFromMenu(entry);
    }
    for (const auto& id : std::views::reverse(m_toolWindows)) {
        m_toolWindowManager.unregisterToolWindow(id);
    }
    // The Tool Window Manager may destroy the contents only once the event loop
    // runs, but they need the plugin object.
    for (const auto& content : m_contents) {
        delete content.data();
    }
    for (const auto& id : std::views::reverse(m_actions)) {
        m_actionRegistry.unregisterAction(id);
    }

    m_menuEntries.clear();
    m_toolWindows.clear();
    m_contents.clear();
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
    if (!canContribute(uniqueId)) { return; }
    // The registry refuses an ID that is in use.
    const bool isNew = !m_actionRegistry.actions().contains(uniqueId);
    m_actionRegistry.registerAction(action, uniqueId, std::move(description),
                                    defaultKeySequences);
    if (isNew) { m_actions.push_back(uniqueId); }
}

void PluginContributions::unregisterAction(const HierarchicalId& uniqueId)
{
    if (!canRemove() || !isOwn(uniqueId)) { return; }
    m_actionRegistry.unregisterAction(uniqueId);
    std::erase(m_actions, uniqueId);
}

MenuEntryHandle PluginContributions::addActionToMenu(
    const HierarchicalId& menuId, const HierarchicalId& actionId,
    const std::optional<HierarchicalId>& before)
{
    if (!canContribute()) { return {}; }
    return remember(m_actionRegistry.addActionToMenu(menuId, actionId, before));
}

MenuEntryHandle PluginContributions::addSeparatorToMenu(
    const HierarchicalId& menuId, const std::optional<HierarchicalId>& before)
{
    if (!canContribute()) { return {}; }
    return remember(m_actionRegistry.addSeparatorToMenu(menuId, before));
}

MenuEntryHandle PluginContributions::addSubmenu(
    const HierarchicalId& menuId, const HierarchicalId& submenuId,
    const QString& title, const std::optional<HierarchicalId>& before)
{
    if (!canContribute(submenuId)) { return {}; }
    return remember(
        m_actionRegistry.addSubmenu(menuId, submenuId, title, before));
}

void PluginContributions::removeFromMenu(MenuEntryHandle handle)
{
    if (!canRemove()) { return; }
    if (std::erase(m_menuEntries, handle) > 0) {
        m_actionRegistry.removeFromMenu(handle);
    }
}

bool PluginContributions::registerToolWindow(
    const ToolWindowDescriptor& descriptor, ToolWindowFactory factory)
{
    if (!canContribute(descriptor.id())) { return false; }
    // An empty factory is for the Tool Window Manager to refuse.
    if (factory) {
        factory = [this, create = std::move(factory)] {
            auto* content = create();
            watchContent(content);
            return content;
        };
    }
    if (!m_toolWindowManager.registerToolWindow(descriptor,
                                                std::move(factory))) {
        return false;
    }
    m_toolWindows.push_back(descriptor.id());
    return true;
}

bool PluginContributions::registerToolWindow(
    const ToolWindowDescriptor& descriptor, QWidget* content)
{
    if (!canContribute(descriptor.id())) {
        discard(content);
        return false;
    }
    if (!m_toolWindowManager.registerToolWindow(descriptor, content)) {
        return false;
    }
    m_toolWindows.push_back(descriptor.id());
    watchContent(content);
    return true;
}

bool PluginContributions::unregisterToolWindow(const HierarchicalId& id)
{
    if (!canRemove() || !isOwn(id)) { return false; }
    std::erase(m_toolWindows, id);
    return m_toolWindowManager.unregisterToolWindow(id);
}

bool PluginContributions::isRegistered(const HierarchicalId& id) const
{
    return isOnGuiThread() && m_toolWindowManager.isRegistered(id);
}

void PluginContributions::activate(const HierarchicalId& id)
{
    if (canContribute(id)) { m_toolWindowManager.activate(id); }
}

void PluginContributions::show(const HierarchicalId& id)
{
    if (canContribute(id)) { m_toolWindowManager.show(id); }
}

void PluginContributions::hide(const HierarchicalId& id)
{
    if (canContribute(id)) { m_toolWindowManager.hide(id); }
}

bool PluginContributions::isVisible(const HierarchicalId& id) const
{
    return isOnGuiThread() && m_toolWindowManager.isVisible(id);
}

bool PluginContributions::addTitleAction(const HierarchicalId& id,
                                         QAction* action)
{
    if (!canContribute(id)) {
        discard(action);
        return false;
    }
    return m_toolWindowManager.addTitleAction(id, action);
}

MenuContainerInterface* PluginContributions::optionsMenu(
    const HierarchicalId& id)
{
    return canContribute(id) ? m_toolWindowManager.optionsMenu(id) : nullptr;
}

bool PluginContributions::canContribute() const
{
    if (!isOnGuiThread()) { return false; }
    if (!m_open) {
        m_logger->error(
            "Refusing a call of plugin {}: it can use its Plugin Context only "
            "from start() until stop() returns",
            m_pluginId);
    }
    return m_open;
}

bool PluginContributions::canContribute(const HierarchicalId& id) const
{
    return canContribute() && isOwn(id);
}

bool PluginContributions::canRemove() const
{
    return isOnGuiThread() && m_open;
}

bool PluginContributions::isOnGuiThread() const
{
    if (QThread::currentThread() == m_guiThread) { return true; }
    m_logger->error(
        "Refusing a call of plugin {}: it can use its Plugin Context only on "
        "the GUI thread",
        m_pluginId);
    return false;
}

bool PluginContributions::isOwn(const HierarchicalId& id) const
{
    if (id.begin() != id.end() && std::string_view{*id.begin()} == m_pluginId) {
        return true;
    }
    m_logger->error(
        R"(Refusing a call of plugin {}: the first level of the ID "{}" isn't )"
        "its Plugin ID (see PluginContext::makeId())",
        m_pluginId, id.name());
    return false;
}

MenuEntryHandle PluginContributions::remember(MenuEntryHandle entry)
{
    if (entry != MenuEntryHandle{}) { m_menuEntries.push_back(entry); }
    return entry;
}

void PluginContributions::watchContent(QWidget* content)
{
    std::erase_if(m_contents,
                  [](const auto& watched) { return watched.isNull(); });
    m_contents.emplace_back(content);
}
