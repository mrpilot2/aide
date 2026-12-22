#include "mocksettingsdialog.hpp"

#include <iostream>
#include <utility>

#include <QAbstractItemModel>
#include <QItemSelection>

using aide::core::UserSelection;
using aide::test::MockSettingsDialog;

UserSelection MockSettingsDialog::executeDialog()
{
    settingsDialogWasExecuted = true;
    if (whileOpen) { whileOpen(); }
    return userShallAcceptDialog ? UserSelection::Ok : UserSelection::Cancel;
}

bool MockSettingsDialog::wasSettingsDialogExecuted() const
{
    return settingsDialogWasExecuted;
}

void MockSettingsDialog::setTreeModel(std::shared_ptr<QAbstractItemModel> model)
{
    currentTreeModel = std::move(model);
}

QAbstractItemModel* MockSettingsDialog::treeModel() const
{
    return currentTreeModel.get();
}

void MockSettingsDialog::simulateWhileOpen(std::function<void()> action)
{
    whileOpen = std::move(action);
}

void MockSettingsDialog::forwardSelectionTo(
    core::SettingsDialogChangePageController& controller)
{
    selectionController = &controller;
}

void MockSettingsDialog::setSelectedPageDisplayName(
    const std::string& displayName)
{
    currentDisplayName = displayName;
}

const std::string& MockSettingsDialog::displayName() const
{
    return currentDisplayName;
}

void MockSettingsDialog::showSelectedPageWidget(QWidget* widget)
{
    settingsWidget = widget;
}

void MockSettingsDialog::showEmptyPageWidget()
{
    settingsWidget = nullptr;
}

void MockSettingsDialog::setSearchHistory(const QStringList& entries)
{
    searchHistoryEntries = entries;
}

const QStringList& MockSettingsDialog::searchHistory() const
{
    return searchHistoryEntries;
}

QWidget* MockSettingsDialog::currentlyShownWidget() const
{
    return settingsWidget;
}

void MockSettingsDialog::showResetLabel(const bool show)
{
    resetLabelIsVisible = show;
}

bool MockSettingsDialog::isResetLabelVisible() const
{
    return resetLabelIsVisible;
}

void MockSettingsDialog::enableApplyButton(const bool enable)
{
    applyButtonIsEnabled = enable;
}

bool MockSettingsDialog::isApplyButtonEnabled() const
{
    return applyButtonIsEnabled;
}

void MockSettingsDialog::showHelpButton(const bool show)
{
    helpButtonIsVisible = show;
}

bool MockSettingsDialog::isHelpButtonVisible() const
{
    return helpButtonIsVisible;
}

void MockSettingsDialog::enableHelpButton(const bool enable)
{
    helpButtonIsEnabled = enable;
}

bool MockSettingsDialog::isHelpButtonEnabled() const
{
    return helpButtonIsEnabled;
}

void MockSettingsDialog::simulateUserAcceptsDialog(const bool accept)
{
    userShallAcceptDialog = accept;
}
void MockSettingsDialog::restoreGeometryAndState(
    const core::SettingsDialogGeometryAndStateData data)
{
    geometryAndStateData = data;
}

void MockSettingsDialog::setSelectedGroupIndex(const QModelIndex& index)
{
    selectedGroupIndex = index;

    if (selectionController != nullptr && index.isValid()) {
        selectionController->changeSelectedPage({index, index}, {});
    }
}

const QModelIndex& MockSettingsDialog::getSelectedGroupIndex() const
{
    return selectedGroupIndex;
}

aide::core::SettingsDialogGeometryAndStateData
MockSettingsDialog::currentGeometry() const
{
    return geometryAndStateData;
}

void MockSettingsDialog::setHelpTopic(const HelpTopicId& topic)
{
    currentHelpTopic = topic;
}

const aide::HelpTopicId& MockSettingsDialog::helpTopic() const
{
    return currentHelpTopic;
}

void MockSettingsDialog::setContextHelpShortcuts(
    const QList<QKeySequence>& shortcuts)
{
    currentContextHelpShortcuts = shortcuts;
}

const QList<QKeySequence>& MockSettingsDialog::contextHelpShortcuts() const
{
    return currentContextHelpShortcuts;
}
