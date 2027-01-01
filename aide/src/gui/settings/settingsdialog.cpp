#include "settingsdialog.hpp"

#include <utility>

#include <QAbstractItemModel>
#include <QAction>
#include <QKeySequence>
#include <QLayout>
#include <QLineEdit>
#include <QList>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QStringList>
#include <QWidget>

#include <aide/gui/widgets/searchlineedit.hpp>
#include <aide/widgethelptopic.hpp>

#include "changedetector.hpp"
#include "treeitem.hpp"
#include "ui_settingsdialog.h"

using aide::core::SettingsDialogGeometryAndStateData;
using aide::core::TreeItem;
using aide::core::UserSelection;
using aide::gui::SettingsDialog;

SettingsDialog::SettingsDialog(QWidget* parent)
    : QDialog(parent)
    , ui(std::make_unique<Ui::SettingsDialog>())
    , m_contextHelpAction(new QAction(this))
{
    ui->setupUi(this);

    ui->leaveDialogButtonBox->button(QDialogButtonBox::Apply)
        ->setEnabled(false);
    ui->helpButtonBox->button(QDialogButtonBox::Help)->setEnabled(false);

    ui->treeView->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
    ui->treeView->header()->setStretchLastSection(false);
    ui->treeView->header()->setVisible(false);

    ui->resetLabel->hide();

    // Line the page area up with the page tree: the heading row is as tall as
    // the search field, so its text is centered on it, and the page starts
    // where the tree does.
    ui->displayNameLabel->setMinimumHeight(
        ui->searchLineEdit->sizeHint().height());
    ui->settingsPageLayout->setVerticalSpacing(ui->treeLayout->spacing());

    // The main window's Context Help shortcut does not fire while this modal
    // dialog is open, so the dialog has its own; it gets its keys from the
    // Keymap each time it opens.
    addAction(m_contextHelpAction);

    ui->splitter->setStretchFactor(0, 0);
    ui->splitter->setStretchFactor(1, 3);
}

SettingsDialog::~SettingsDialog()
{
    // Settings pages are owned by the SettingsPageRegistry (a shared_ptr,
    // frequently a make_shared allocation where the object lives inside the
    // control block). QScrollArea::setWidget took Qt ownership of whichever
    // page is currently shown, so Qt's child deletion would call operator
    // delete / free() on a pointer it does not own - corrupting the heap for a
    // make_shared page. Release the current page first so only its real owner
    // frees it. The default placeholder widget is ours, so delete it here.
    ui->settingsPageScrollArea->takeWidget();
    // NOLINTNEXTLINE
    delete ui->defaultScrollAreaWidget;
}

void SettingsDialog::setController(SettingsDialogControllerPtr controller)
{
    settingsController = std::move(controller);
    connectSignals();
}

void SettingsDialog::connectSignals()
{
    connect(ui->resetLabel, &QLabel::linkActivated, settingsController.get(),
            &SettingsDialogController::onUserWantsToResetCurrentPage);
    connect(ui->leaveDialogButtonBox->button(QDialogButtonBox::Apply),
            &QPushButton::clicked, settingsController.get(),
            &SettingsDialogController::onUserWantsToApplySettingsPages);
    connect(ui->helpButtonBox, &QDialogButtonBox::helpRequested,
            settingsController.get(),
            &SettingsDialogController::onUserWantsHelpForCurrentPage);
    connect(m_contextHelpAction, &QAction::triggered, settingsController.get(),
            &SettingsDialogController::onUserWantsContextHelp);
    connect(ui->searchLineEdit, &QLineEdit::textChanged,
            settingsController.get(),
            &SettingsDialogController::onUserChangedSearchPattern);
    connect(ui->searchLineEdit, &QLineEdit::returnPressed,
            settingsController.get(),
            &SettingsDialogController::onUserCommittedSearchPattern);
}

void SettingsDialog::restoreGeometryAndState(
    const SettingsDialogGeometryAndStateData geometryAndStateData)
{
    this->restoreGeometry(geometryAndStateData.dialogGeometry);
    ui->splitter->restoreGeometry(geometryAndStateData.splitterGeometry);
    ui->splitter->restoreState(geometryAndStateData.splitterState);
    ui->treeView->restoreGeometry(geometryAndStateData.treeViewGeometry);
}

void SettingsDialog::setSelectedGroupIndex(const QModelIndex& index)
{
    if (!index.isValid()) { return; }
    ui->treeView->selectionModel()->setCurrentIndex(
        index, QItemSelectionModel::SelectionFlag::ClearAndSelect |
                   QItemSelectionModel::SelectionFlag::Rows);
}

SettingsDialogGeometryAndStateData SettingsDialog::currentGeometry() const
{
    SettingsDialogGeometryAndStateData dialogGeometryAndStateData;
    dialogGeometryAndStateData.dialogGeometry   = this->saveGeometry();
    dialogGeometryAndStateData.splitterGeometry = ui->splitter->saveGeometry();
    dialogGeometryAndStateData.splitterState    = ui->splitter->saveState();
    dialogGeometryAndStateData.treeViewGeometry = ui->treeView->saveGeometry();

    auto selectedIndexes = ui->treeView->selectionModel()->selectedIndexes();
    if (!selectedIndexes.empty()) {
        auto index                            = selectedIndexes.at(0);
        const QAbstractItemModel* sourceModel = ui->treeView->model();

        if (auto* proxy =
                qobject_cast<QSortFilterProxyModel*>(ui->treeView->model())) {
            index       = proxy->mapToSource(index);
            sourceModel = proxy->sourceModel();
        }

        if (index.isValid()) {
            const auto completeGroupIndex =
                sourceModel->index(index.row(), 0, index.parent());
            const auto* const treeItem =
                static_cast<TreeItem*>(completeGroupIndex.internalPointer());
            const auto completeGroupString{
                treeItem->getHiddenUserData().toString()};

            dialogGeometryAndStateData.selectedTreeViewItem =
                completeGroupString;
        }
    }

    return dialogGeometryAndStateData;
}

UserSelection SettingsDialog::executeDialog()
{
    return this->exec() == QDialog::Accepted ? UserSelection::Ok
                                             : UserSelection::Cancel;
}

void SettingsDialog::setTreeModel(
    const std::shared_ptr<QAbstractItemModel> model)
{
    ui->treeView->setModel(model.get());
    ui->treeView->resizeColumnToContents(0);

    connect(ui->treeView->selectionModel(),
            &QItemSelectionModel::selectionChanged, settingsController.get(),
            &SettingsDialogController::onUserChangedSelectedPage);

    connect(model.get(), &QAbstractItemModel::modelAboutToBeReset, this,
            &SettingsDialog::rememberExpandedGroups);
    connect(model.get(), &QAbstractItemModel::modelReset, this,
            &SettingsDialog::restoreExpandedGroups);
}

void SettingsDialog::rememberExpandedGroups()
{
    m_expandedGroups.clear();
    collectExpandedGroups(QModelIndex(), {});
}

void SettingsDialog::restoreExpandedGroups()
{
    expandRememberedGroups(QModelIndex(), {});
    m_expandedGroups.clear();
}

void SettingsDialog::collectExpandedGroups(const QModelIndex& parent,
                                           const QStringList& parentPath)
{
    const auto* model = ui->treeView->model();
    for (int row = 0; row < model->rowCount(parent); ++row) {
        const auto index = model->index(row, 0, parent);
        if (!ui->treeView->isExpanded(index)) { continue; }

        const auto path = parentPath + QStringList{index.data().toString()};
        m_expandedGroups.append(path);
        collectExpandedGroups(index, path);
    }
}

void SettingsDialog::expandRememberedGroups(const QModelIndex& parent,
                                            const QStringList& parentPath)
{
    const auto* model = ui->treeView->model();
    for (int row = 0; row < model->rowCount(parent); ++row) {
        const auto index = model->index(row, 0, parent);
        const auto path  = parentPath + QStringList{index.data().toString()};
        if (!m_expandedGroups.contains(path)) { continue; }

        ui->treeView->expand(index);
        expandRememberedGroups(index, path);
    }
}

void SettingsDialog::setSelectedPageDisplayName(const std::string& displayName)
{
    ui->displayNameLabel->setText(QString::fromStdString(displayName));
}

void SettingsDialog::showSelectedPageWidget(QWidget* widget)
{
    auto* oldWidget = ui->settingsPageScrollArea->takeWidget();

    ui->settingsPageScrollArea->setWidget(widget);

    // Pages are hidden up front when the dialog opens, and
    // QScrollArea::setWidget does not reliably re-show an explicitly hidden
    // widget when it is set while nested inside the search auto-selection flow.
    // Show it explicitly so the auto-selected page renders instead of showing
    // an empty panel.
    if (widget != nullptr) { widget->show(); }

    // The dialog lays out the page area, so a page's own layout margins would
    // only add a gap between the page heading and the page content.
    if (widget != nullptr && widget->layout() != nullptr) {
        widget->layout()->setContentsMargins({});
    }

    if (oldWidget != widget) {
        unInstallChangeDetector(oldWidget);
        installChangeDetector(widget);
    }
}

void SettingsDialog::setSearchHistory(const QStringList& entries)
{
    ui->searchLineEdit->setHistory(entries);
}

void SettingsDialog::showEmptyPageWidget()
{
    auto* oldWidget = ui->settingsPageScrollArea->takeWidget();

    ui->settingsPageScrollArea->setWidget(ui->defaultScrollAreaWidget);

    if (oldWidget != ui->defaultScrollAreaWidget) {
        unInstallChangeDetector(oldWidget);
        installChangeDetector(ui->defaultScrollAreaWidget);
    }
}

void SettingsDialog::showResetLabel(const bool show)
{
    ui->resetLabel->setVisible(show);
}

void SettingsDialog::enableApplyButton(const bool enable)
{
    ui->leaveDialogButtonBox->button(QDialogButtonBox::Apply)
        ->setEnabled(enable);
}

void SettingsDialog::showHelpButton(const bool show)
{
    ui->helpButtonBox->button(QDialogButtonBox::Help)->setVisible(show);
}

void SettingsDialog::enableHelpButton(const bool enable)
{
    ui->helpButtonBox->button(QDialogButtonBox::Help)->setEnabled(enable);
}

void SettingsDialog::setHelpTopic(const HelpTopicId& topic)
{
    aide::setHelpTopic(this, topic);
}

void SettingsDialog::setContextHelpShortcuts(
    const QList<QKeySequence>& shortcuts)
{
    m_contextHelpAction->setShortcuts(shortcuts);
}

void SettingsDialog::installChangeDetector(QObject* widget) const
{
    gui::installChangeDetector(widget, settingsController);
}

void SettingsDialog::unInstallChangeDetector(QObject* widget) const
{
    gui::unInstallChangeDetector(widget, settingsController);
}
