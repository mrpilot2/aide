#include "toolwindowlayoutcommands.hpp"

#include <utility>

#include <QAction>
#include <QMenu>

#include <aide/aideconstants.hpp>
#include <aide/menucontainerinterface.hpp>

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
    connect(m_custom, &QMenu::aboutToShow, this,
            &ToolWindowLayoutCommands::fillCustomMenu);

    layouts->addSeparator();
    auto* saveAsNew = new QAction(tr("Save Current Layout as New…"), this);
    connect(saveAsNew, &QAction::triggered, this,
            &ToolWindowLayoutCommands::saveAsNew);
    layouts->addAction(saveAsNew);
    m_actionRegistry->registerAction(saveAsNew, ids.LAYOUTS_SAVE_AS_NEW,
                                     saveAsNew->text().toStdString());

    connect(layouts, &QMenu::aboutToShow, this, [this] {
        m_default->setChecked(!m_manager.appliedLayout().has_value() &&
                              m_manager.isDefaultLayoutApplied());
    });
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

void ToolWindowLayoutCommands::fillCustomMenu()
{
    // Deletes the entries and submenus of the last time.
    for (auto* action : m_custom->actions()) {
        m_custom->removeAction(action);
        action->deleteLater();
        if (auto* menu = action->menu(); menu != nullptr) {
            menu->deleteLater();
        }
    }

    if (m_manager.layouts().isEmpty()) {
        m_custom->addAction(tr("No saved layouts"))->setEnabled(false);
        return;
    }

    addLayoutEntries(m_custom, &ToolWindowLayoutCommands::apply, true);
    m_custom->addSeparator();
    auto* renameMenu = new QMenu(tr("Rename"), m_custom);
    addLayoutEntries(renameMenu, &ToolWindowLayoutCommands::rename, false);
    m_custom->addMenu(renameMenu);
    auto* deleteMenu = new QMenu(tr("Delete"), m_custom);
    addLayoutEntries(deleteMenu, &ToolWindowLayoutCommands::remove, false);
    m_custom->addMenu(deleteMenu);
}

void ToolWindowLayoutCommands::addLayoutEntries(
    QMenu* menu, void (ToolWindowLayoutCommands::*run)(const QString&),
    bool checkable)
{
    const auto applied = m_manager.appliedLayout();
    for (const auto& name : m_manager.layouts()) {
        auto* action = menu->addAction(name);
        if (checkable) {
            action->setCheckable(true);
            action->setChecked(applied == name);
        }
        connect(action, &QAction::triggered, this,
                [this, run, name] { (this->*run)(name); });
    }
}

void ToolWindowLayoutCommands::apply(const QString& name)
{
    m_manager.applyLayout(name);
}

void ToolWindowLayoutCommands::remove(const QString& name)
{
    m_manager.deleteLayout(name);
}
