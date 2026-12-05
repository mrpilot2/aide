#include "toolwindowlayoutcommands.hpp"

#include <algorithm>
#include <utility>
#include <vector>

#include <QAction>
#include <QMenu>

#include <aide/aideconstants.hpp>
#include <aide/menucontainerinterface.hpp>

using aide::HierarchicalId;
using aide::constants::CONSTANTS;
using aide::core::ToolWindowLayoutCommands;

ToolWindowLayoutCommands::ToolWindowLayoutCommands(
    ActionRegistryInterfacePtr actionRegistry,
    ToolWindowManagerInterface& manager, ToolWindowLayoutNamePrompt& prompt)
    : m_actionRegistry{std::move(actionRegistry)}
    , m_manager{manager}
    , m_prompt{prompt}
{
    const auto& ids = CONSTANTS();
    // The main window created the Layouts menu; createMenu() returns it.
    auto* layouts = m_actionRegistry->createMenu(ids.WINDOW_LAYOUTS)->menu();

    m_default = new QAction(tr("Default"), this);
    m_default->setCheckable(true);
    connect(m_default, &QAction::triggered, this,
            [this] { m_manager.applyDefaultLayout(); });
    layouts->addAction(m_default);
    m_actionRegistry->registerAction(m_default, ids.LAYOUTS_DEFAULT,
                                     m_default->text().toStdString());

    m_custom =
        m_actionRegistry->createMenu(ids.LAYOUTS_CUSTOM, layouts)->menu();
    m_custom->setTitle(tr("Custom"));
    layouts->addMenu(m_custom);
    m_renameMenu =
        m_actionRegistry->createMenu(ids.LAYOUTS_CUSTOM_RENAME, m_custom)
            ->menu();
    m_renameMenu->setTitle(tr("Rename"));
    m_deleteMenu =
        m_actionRegistry->createMenu(ids.LAYOUTS_CUSTOM_DELETE, m_custom)
            ->menu();
    m_deleteMenu->setTitle(tr("Delete"));
    m_noLayouts = new QAction(tr("No saved layouts"), this);
    m_noLayouts->setEnabled(false);

    layouts->addSeparator();
    auto* saveAsNew = new QAction(tr("Save Current Layout as New…"), this);
    connect(saveAsNew, &QAction::triggered, this,
            &ToolWindowLayoutCommands::saveAsNew);
    layouts->addAction(saveAsNew);
    m_actionRegistry->registerAction(saveAsNew, ids.LAYOUTS_SAVE_AS_NEW,
                                     saveAsNew->text().toStdString());

    connect(layouts, &QMenu::aboutToShow, this,
            &ToolWindowLayoutCommands::updateChecks);
    connect(m_custom, &QMenu::aboutToShow, this,
            &ToolWindowLayoutCommands::updateChecks);
    connect(&m_manager, &ToolWindowManagerInterface::layoutsChanged, this,
            &ToolWindowLayoutCommands::syncLayouts);
    syncLayouts();
}

ToolWindowLayoutCommands::~ToolWindowLayoutCommands()
{
    // The actions go with this object; the shortcuts stay stored.
    for (const auto& [name, entry] : m_entries) {
        m_actionRegistry->unregisterAction(applyId(*entry));
        m_actionRegistry->unregisterAction(renameId(*entry));
        m_actionRegistry->unregisterAction(removeId(*entry));
    }
}

std::string ToolWindowLayoutCommands::idLevel(const QString& name)
{
    auto level = name;
    level.replace(QChar(u'/'), QChar(u'∕'));
    return level.toStdString();
}

void ToolWindowLayoutCommands::saveAsNew()
{
    const auto name = m_prompt.askForName(tr("Save Current Layout as New"), {},
                                          [this](const QString& candidate) {
                                              return nameProblem(candidate, {});
                                          });
    if (name.has_value()) { m_manager.saveLayoutAs(*name); }
}

void ToolWindowLayoutCommands::rename(const QString& name)
{
    const auto newName =
        m_prompt.askForName(tr("Rename Layout"), name,
                            [this, current = name](const QString& candidate) {
                                return nameProblem(candidate, current);
                            });
    if (newName.has_value()) { m_manager.renameLayout(name, *newName); }
}

QString ToolWindowLayoutCommands::nameProblem(const QString& candidate,
                                              const QString& current) const
{
    const auto trimmed = candidate.trimmed();
    if (trimmed.isEmpty()) { return tr("Enter a name for the layout."); }
    if (trimmed != current && m_manager.layouts().contains(trimmed)) {
        return tr("A layout with this name already exists.");
    }
    return {};
}

void ToolWindowLayoutCommands::apply(const QString& name)
{
    m_manager.applyLayout(name);
}

void ToolWindowLayoutCommands::remove(const QString& name)
{
    m_manager.deleteLayout(name);
}

void ToolWindowLayoutCommands::syncLayouts()
{
    const auto names = m_manager.layouts();
    std::vector<QString> removed;
    for (const auto& [name, entry] : m_entries) {
        if (!names.contains(name)) { removed.push_back(name); }
    }
    std::vector<QString> added;
    for (const auto& name : names) {
        if (!m_entries.contains(name)) { added.push_back(name); }
    }

    // The manager reports each save, rename and delete on its own, so one
    // name gone and one new is a rename: the shortcut goes along.
    if (removed.size() == 1 && added.size() == 1) {
        const auto shortcuts = removeEntry(removed.front());
        addEntry(added.front());
        if (!shortcuts.isEmpty()) {
            m_actionRegistry->modifyShortcutsForAction(
                applyId(*m_entries.at(added.front())), shortcuts);
        }
    } else {
        for (const auto& name : removed) {
            removeEntry(name);
        }
        for (const auto& name : added) {
            addEntry(name);
        }
    }
    fillCustomMenus();
}

void ToolWindowLayoutCommands::addEntry(const QString& name)
{
    auto entry   = std::make_unique<LayoutEntry>();
    entry->level = idLevel(name);
    entry->apply =
        registerEntry(applyId(*entry), name, &ToolWindowLayoutCommands::apply);
    entry->apply->setCheckable(true);
    entry->rename = registerEntry(renameId(*entry), name,
                                  &ToolWindowLayoutCommands::rename);
    entry->remove = registerEntry(removeId(*entry), name,
                                  &ToolWindowLayoutCommands::remove);
    m_entries.insert_or_assign(name, std::move(entry));
}

QList<QKeySequence> ToolWindowLayoutCommands::removeEntry(const QString& name)
{
    const auto it = m_entries.find(name);
    if (it == m_entries.end()) { return {}; }
    const auto& entry = *it->second;

    QList<QKeySequence> applyShortcuts;
    const auto& actions = m_actionRegistry->actions();
    for (const auto& id : {applyId(entry), renameId(entry), removeId(entry)}) {
        const auto registered = actions.find(id);
        if (registered == actions.end()) { continue; }
        const auto userShortcuts = registered->second.keySequences;
        if (id == applyId(entry)) { applyShortcuts = userShortcuts; }
        // A layout saved later under this name starts without them.
        if (!userShortcuts.isEmpty()) {
            m_actionRegistry->modifyShortcutsForAction(id, {});
        }
        m_actionRegistry->unregisterAction(id);
    }
    // Later: one of them may be the entry the user just picked.
    for (auto* action : {entry.apply, entry.rename, entry.remove}) {
        action->deleteLater();
    }
    m_entries.erase(it);
    return applyShortcuts;
}

QAction* ToolWindowLayoutCommands::registerEntry(
    const HierarchicalId& id, const QString& name,
    void (ToolWindowLayoutCommands::*run)(const QString&))
{
    auto* action = new QAction(name, this);
    connect(action, &QAction::triggered, this,
            [this, run, name] { (this->*run)(name); });
    m_actionRegistry->registerAction(action, id, name.toStdString());
    return action;
}

void ToolWindowLayoutCommands::fillCustomMenus()
{
    // The menus own only their separators; clear() leaves the entries.
    m_custom->clear();
    m_renameMenu->clear();
    m_deleteMenu->clear();

    const auto names = m_manager.layouts();
    if (names.isEmpty()) {
        m_custom->addAction(m_noLayouts);
        return;
    }
    for (const auto& name : names) {
        const auto& entry = m_entries.at(name);
        m_custom->addAction(entry->apply);
        m_renameMenu->addAction(entry->rename);
        m_deleteMenu->addAction(entry->remove);
    }
    m_custom->addSeparator();
    m_custom->addMenu(m_renameMenu);
    m_custom->addMenu(m_deleteMenu);
    updateChecks();
}

void ToolWindowLayoutCommands::updateChecks()
{
    const auto applied = m_manager.appliedLayout();
    m_default->setChecked(!applied.has_value() &&
                          m_manager.isDefaultLayoutApplied());
    for (const auto& [name, entry] : m_entries) {
        entry->apply->setChecked(applied == name);
    }
}

HierarchicalId ToolWindowLayoutCommands::applyId(const LayoutEntry& entry)
{
    return CONSTANTS().LAYOUTS_CUSTOM.addLevel(entry.level.c_str());
}

HierarchicalId ToolWindowLayoutCommands::renameId(const LayoutEntry& entry)
{
    return CONSTANTS().LAYOUTS_CUSTOM_RENAME.addLevel(entry.level.c_str());
}

HierarchicalId ToolWindowLayoutCommands::removeId(const LayoutEntry& entry)
{
    return CONSTANTS().LAYOUTS_CUSTOM_DELETE.addLevel(entry.level.c_str());
}
