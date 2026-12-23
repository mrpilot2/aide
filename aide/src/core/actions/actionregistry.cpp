#include "actionregistry.hpp"

#include <utility>

#include <QAction>
#include <QMenu>
#include <QMenuBar>
#include <QToolBar>

#include <aide/settingsinterface.hpp>

#include "menucontainer.hpp"

using aide::Action;
using aide::ActionRegistry;
using aide::HierarchicalId;
using aide::LoggerPtr;
using aide::MenuContainerInterface;
using aide::MenuEntryHandle;

namespace
{
    void removeFromMenusAndToolBars(QAction* action)
    {
        // Collected first: a tool bar also associates the button it made for
        // the action, and removing the action destroys that button.
        std::vector<QWidget*> widgets;
        const auto objects = action->associatedObjects();
        for (auto* object : objects) {
            if (qobject_cast<QMenu*>(object) != nullptr ||
                qobject_cast<QMenuBar*>(object) != nullptr ||
                qobject_cast<QToolBar*>(object) != nullptr) {
                widgets.push_back(qobject_cast<QWidget*>(object));
            }
        }
        for (auto* widget : widgets) {
            widget->removeAction(action);
        }
    }
} // namespace

ActionRegistry::ActionRegistry(SettingsInterface& settingsInterface,
                               LoggerPtr loggerInterface)
    : settings{settingsInterface}
    , logger{std::move(loggerInterface)}
{}

void ActionRegistry::registerAction(QAction* action,
                                    const HierarchicalId& uniqueId)
{
    registerAction(action, uniqueId, "", {});
}

void ActionRegistry::registerAction(QAction* action,
                                    const HierarchicalId& uniqueId,
                                    std::string description)
{
    registerAction(action, uniqueId, std::move(description), {});
}

void ActionRegistry::registerAction(
    QAction* action, const HierarchicalId& uniqueId,
    const std::vector<QKeySequence>& defaultKeySequences)
{
    registerAction(action, uniqueId, "", defaultKeySequences);
}

void ActionRegistry::registerAction(
    QAction* action, const HierarchicalId& uniqueId,
    const std::string description,
    const std::vector<QKeySequence>& defaultKeySequences)
{
    if (m_actions.contains(uniqueId)) {
        logger->warn(
            R"(Action with id "{}" is already registered. This is either a "
            "programming error or results from conflicting plugins. This "
            "action cannot be found with "Find Action"  and will not be "
            "displayed in the keymap.")",
            uniqueId.name());
        return;
    }

    logger->trace(
        R"(Register new action "{}" with description "{}" and default sequence "{}")",
        uniqueId.name(), description, printKeySequences(defaultKeySequences));

    QList<QKeySequence> qtDefaultSequences;
    for (const auto& seq : defaultKeySequences) {
        qtDefaultSequences << seq;
    }

    const auto userKeySequences = loadUserKeySequences(uniqueId);

    const Action detailedAction{.action              = action,
                                .description         = description,
                                .defaultKeySequences = qtDefaultSequences,
                                .keySequences        = userKeySequences};

    if (action != nullptr) {
        action->setStatusTip(QString::fromStdString(description));
        const auto shortcuts = detailedAction.getActiveKeySequences();
        action->setShortcuts(shortcuts.size() == 1 && shortcuts.at(0).isEmpty()
                                 ? QList<QKeySequence>()
                                 : shortcuts);
    }
    m_actions.try_emplace(uniqueId, detailedAction);
}

QList<QKeySequence> ActionRegistry::loadUserKeySequences(
    const HierarchicalId& uniqueId) const
{
    auto settingsId{HierarchicalId("Keymap")};
    for (const auto* i : uniqueId) {
        settingsId.addLevel(i);
    }
    if (settings.value(settingsId) == QVariant()) { return {}; }
    return QKeySequence::listFromString(settings.value(settingsId).toString());
}

void ActionRegistry::unregisterAction(const HierarchicalId& uniqueId)
{
    const auto node = m_actions.extract(uniqueId);
    if (node.empty()) { return; }

    if (QAction* action = node.mapped().action; action != nullptr) {
        removeFromMenusAndToolBars(action);
        std::erase_if(m_menuEntries, [action](const auto& item) {
            return item.second.action == action;
        });
    }
    logger->trace(R"(Unregister action "{}")", uniqueId.name());
}

void ActionRegistry::modifyShortcutsForAction(
    const HierarchicalId id, const QList<QKeySequence>& shortcuts)
{
    auto settingsId{HierarchicalId("Keymap")};
    for (const auto* i : id) {
        settingsId.addLevel(i);
    }

    auto& act = m_actions.at(id);

    if (act.action != nullptr) { act.action->setShortcuts(shortcuts); }

    if (Action::areKeySequencesTheSame(shortcuts, act.defaultKeySequences)) {
        act.keySequences.clear();
        settings.removeKey(settingsId);
    } else {
        act.keySequences = shortcuts;
        settings.setValue(settingsId, QKeySequence::listToString(shortcuts));
    }
}

const std::map<HierarchicalId, Action>& ActionRegistry::actions() const
{
    return m_actions;
}

std::optional<QAction*> ActionRegistry::action(const HierarchicalId& id) const
{
    if (const auto it = m_actions.find(id); it != m_actions.end()) {
        return it->second.action.data();
    }

    logger->warn(
        "Could not find action by ID {}. Returning empty optional instead.",
        id.name());
    return {};
}

std::string ActionRegistry::printKeySequences(
    const std::vector<QKeySequence>& keySequences)
{
    if (keySequences.empty()) { return ""; }

    std::string combined;

    for (const auto& seq : keySequences) {
        combined += seq.toString().toStdString();
        combined += ", ";
    }
    return combined.erase(combined.size() - 2);
}

MenuContainerInterface* ActionRegistry::createMenu(
    const HierarchicalId& uniqueId)
{
    return createMenu(uniqueId, nullptr);
}

MenuContainerInterface* ActionRegistry::createMenu(
    const HierarchicalId& uniqueId, QWidget* parent)
{
    if (!m_menus.contains(uniqueId)) {
        m_menus.try_emplace(uniqueId, std::make_unique<MenuContainer>(parent));
    }

    return m_menus.at(uniqueId).get();
}

std::optional<MenuContainerInterface*> ActionRegistry::getMenuContainer(
    const HierarchicalId& uniqueId) const
{
    if (const auto it = m_menus.find(uniqueId); it != m_menus.end()) {
        return it->second.get();
    }

    logger->warn(
        "Could not find MenuContainer for Id {}. Returning empty optional "
        "instead.",
        uniqueId.name());
    return {};
}

const std::map<HierarchicalId, aide::MenuContainerInterfacePtr>&
ActionRegistry::menus() const
{
    return m_menus;
}

QMenu* ActionRegistry::findMenu(const HierarchicalId& menuId) const
{
    const auto it = m_menus.find(menuId);
    auto* menu    = it == m_menus.end() ? nullptr : it->second->menu();
    if (menu == nullptr) {
        logger->warn(R"(There is no menu "{}". Nothing is added to it.)",
                     menuId.name());
    }
    return menu;
}

QAction* ActionRegistry::findActionToInsertBefore(
    const QMenu& menu, const HierarchicalId& menuId,
    const std::optional<HierarchicalId>& before) const
{
    if (!before.has_value()) { return nullptr; }

    if (const auto it = m_actions.find(*before);
        it != m_actions.end() && it->second.action != nullptr &&
        menu.actions().contains(it->second.action.data())) {
        return it->second.action;
    }
    logger->warn(
        R"(Action "{}" is not in menu "{}". Adding to the end of the menu instead.)",
        before->name(), menuId.name());
    return nullptr;
}

MenuEntryHandle ActionRegistry::recordMenuEntry(const MenuEntry& entry)
{
    const MenuEntryHandle handle{++m_lastMenuEntry};
    m_menuEntries.try_emplace(handle.value, entry);
    return handle;
}

MenuEntryHandle ActionRegistry::addActionToMenu(
    const HierarchicalId& menuId, const HierarchicalId& actionId,
    const std::optional<HierarchicalId>& before)
{
    auto* menu = findMenu(menuId);
    if (menu == nullptr) { return {}; }

    const auto it = m_actions.find(actionId);
    if (it == m_actions.end() || it->second.action == nullptr) {
        logger->warn(
            R"(Action "{}" is not registered. It is not added to menu "{}".)",
            actionId.name(), menuId.name());
        return {};
    }

    QAction* action = it->second.action;
    // Qt would move the action, and removing it again would then take away
    // an entry that was there before.
    if (menu->actions().contains(action)) {
        logger->warn(
            R"(Action "{}" is already in menu "{}". It is not added again.)",
            actionId.name(), menuId.name());
        return {};
    }

    menu->insertAction(findActionToInsertBefore(*menu, menuId, before), action);
    return recordMenuEntry({.menuId = menuId,
                            .action = action,
                            .kind   = MenuEntry::RegisteredAction{}});
}

MenuEntryHandle ActionRegistry::addSeparatorToMenu(
    const HierarchicalId& menuId, const std::optional<HierarchicalId>& before)
{
    auto* menu = findMenu(menuId);
    if (menu == nullptr) { return {}; }

    auto* separator =
        menu->insertSeparator(findActionToInsertBefore(*menu, menuId, before));
    return recordMenuEntry({.menuId = menuId,
                            .action = separator,
                            .kind   = MenuEntry::Separator{}});
}

MenuEntryHandle ActionRegistry::addSubmenu(
    const HierarchicalId& menuId, const HierarchicalId& submenuId,
    const QString& title, const std::optional<HierarchicalId>& before)
{
    auto* menu = findMenu(menuId);
    if (menu == nullptr) { return {}; }

    if (m_menus.contains(submenuId)) {
        logger->warn(
            R"(There already is a menu "{}". It is not added to menu "{}".)",
            submenuId.name(), menuId.name());
        return {};
    }

    auto* submenu = createMenu(submenuId, menu)->menu();
    submenu->setTitle(title);
    auto* action = menu->insertMenu(
        findActionToInsertBefore(*menu, menuId, before), submenu);
    return recordMenuEntry({.menuId = menuId,
                            .action = action,
                            .kind   = MenuEntry::Submenu{submenuId}});
}

void ActionRegistry::removeFromMenu(const MenuEntryHandle handle)
{
    const auto node = m_menuEntries.extract(handle.value);
    if (node.empty()) { return; }
    const auto& entry = node.mapped();

    if (const auto it = m_menus.find(entry.menuId);
        it != m_menus.end() && it->second->menu() != nullptr &&
        entry.action != nullptr) {
        it->second->menu()->removeAction(entry.action);
    }
    if (std::holds_alternative<MenuEntry::Separator>(entry.kind)) {
        delete entry.action.data();
    } else if (const auto* submenu =
                   std::get_if<MenuEntry::Submenu>(&entry.kind);
               submenu != nullptr) {
        destroySubmenu(submenu->id);
    }
}

void ActionRegistry::destroySubmenu(const HierarchicalId& submenuId)
{
    std::vector<MenuEntryHandle> contents;
    for (const auto& [value, entry] : m_menuEntries) {
        if (entry.menuId == submenuId) { contents.push_back({value}); }
    }
    for (const auto handle : contents) {
        removeFromMenu(handle);
    }

    const auto node = m_menus.extract(submenuId);
    if (node.empty()) { return; }
    // An action in the submenu may be what triggered the removal, so the
    // menu must survive until control returns to the event loop.
    if (auto* menu = node.mapped()->menu(); menu != nullptr) {
        menu->deleteLater();
    }
}
