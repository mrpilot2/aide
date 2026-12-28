#include "showsettingsdialog.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

#include <QItemSelection>
#include <QPersistentModelIndex>
#include <QWidget>

#include <aide/aideconstants.hpp>
#include <aide/settings/settingspage.hpp>

#include "settings/searchpattern.hpp"

using aide::HelpTopicId;
using aide::core::SettingsPageGroupTreeModel;
using aide::core::ShowSettingsDialog;

ShowSettingsDialog::ShowSettingsDialog(
    SettingsDialogWeakPtr dialog, SettingsPageRegistry& registry,
    SettingsInterface& settings, LoggerPtr loggerInterface,
    const ShowHelpUseCase* helpUseCase,
    ActionRegistryInterfacePtr actionRegistry)
    : m_registry(registry)
    , settingsDialog{std::move(dialog)}
    , logger{std::move(loggerInterface)}
    , m_helpUseCase{helpUseCase}
    , m_actionRegistry{std::move(actionRegistry)}
    , saveGeometryAndState(settingsDialog, settings)
    , searchHistory(settings)
{
    QObject::connect(
        &m_registry, &SettingsPageRegistry::pageAdded, &m_registryConnections,
        [this](const SettingsPagePtr& page) { onPageAdded(page); });
    QObject::connect(
        &m_registry, &SettingsPageRegistry::pageRemoved, &m_registryConnections,
        [this](const SettingsPagePtr& page) { onPageRemoved(page); });
}

void ShowSettingsDialog::showSettingsDialog()
{
    showSettingsDialog(nullptr);
}

void ShowSettingsDialog::showSettingsDialog(
    const aide::HierarchicalId& selectedGroup)
{
    showSettingsDialog(&selectedGroup);
}

void ShowSettingsDialog::showSettingsDialog(
    const aide::HierarchicalId* explicitlySelectedGroup)
{
    const auto dialog = settingsDialog.lock();

    if (dialog == nullptr) { return; }

    dialog->showEmptyPageWidget();
    currentlySelectedPage = nullptr;
    m_selectedGroup.clear();
    dialog->setSelectedPageDisplayName("");
    dialog->showHelpButton(isHelpActive());
    dialog->enableHelpButton(false);
    dialog->setContextHelpShortcuts(contextHelpShortcuts());

    treeModel  = std::make_shared<SettingsPageGroupTreeModel>(m_registry);
    proxyModel = std::make_shared<SettingsPageFilterProxyModel>();
    proxyModel->setSourceModel(treeModel.get());
    proxyModel->setSearchPattern(m_currentSearchPattern);
    dialog->setTreeModel(proxyModel);

    saveGeometryAndState.restoreGeometryAndState();

    std::ranges::for_each(pagesSnapshot(), &prepareForDisplay);

    // An explicitly requested page (e.g. NotificationView's "Notification
    // Settings..." overflow entry) always wins over the persisted
    // last-selected page.
    const auto requestedTreeItem =
        explicitlySelectedGroup != nullptr
            ? QString::fromStdString(explicitlySelectedGroup->name())
            : saveGeometryAndState.selectedTreeViewItem();

    if (!requestedTreeItem.isEmpty()) {
        const auto index = treeModel->recursivelyFindSelectedTreeItemIndex(
            requestedTreeItem, QModelIndex());

        dialog->setSelectedGroupIndex(mapFromSourceIndex(index));
    } else {
        dialog->setSelectedGroupIndex(
            mapFromSourceIndex(treeModel->index(0, 0, QModelIndex())));
    }

    dialog->setSearchHistory(searchHistory.entries());

    m_dialogIsOpen    = true;
    const auto result = dialog->executeDialog();
    m_dialogIsOpen    = false;

    saveGeometryAndState.saveGeometryAndState(dialog->currentGeometry());

    commitCurrentSearchPattern();

    if (result == UserSelection::Ok) {
        applyModifiedSettingsPages();
    } else {
        resetModifiedSettingsPages();
    }
}

void ShowSettingsDialog::changeSelectedPage(
    const QItemSelection& selected,
    [[maybe_unused]] const QItemSelection& deselected)
{
    if (selected.indexes().empty()) {
        // Filtering the tree can remove the selected row, in which case the
        // selection model emits selectionChanged() with an empty selection.
        // This is a legitimate runtime event, not a programming error, so it
        // must be handled gracefully instead of throwing.
        //
        // While a search is active this empty selection is only transient: the
        // filter dropped the current row but a best-matching page still exists.
        // Re-run the auto-selection so the panel keeps showing that page
        // instead of blanking out. Only fall back to clearing when nothing
        // matches.
        if (!m_currentSearchPattern.isEmpty() && autoSelectBestMatchingPage()) {
            return;
        }
        clearSelectedPage();
        return;
    }

    checkTreeModelIsInitialized();

    const auto selectedIndex = mapToSourceIndex(selected.indexes().at(0));
    m_selectedGroup = SettingsPageGroupTreeModel::groupNameOf(selectedIndex);

    if (const auto view = settingsDialog.lock(); view != nullptr) {
        updateDisplayName(selectedIndex);

        currentlySelectedPage =
            treeModel->findCorrespondingSettingsPage(selectedIndex);

        if (currentlySelectedPage != nullptr) {
            showSelectedPageWidget(currentlySelectedPage->widget());
            view->showResetLabel(currentlySelectedPage->isModified());
            currentlySelectedPage->highlight(m_currentSearchPattern);
        } else {
            showEmptyPageWidget();
            view->showResetLabel(false);
        }
        view->enableHelpButton(isHelpAvailableForCurrentPage());
        view->setHelpTopic(currentlySelectedPage != nullptr
                               ? currentlySelectedPage->helpTopicId()
                               : HelpTopicId{});
    }
}

void ShowSettingsDialog::searchPatternChanged(const QString& pattern)
{
    m_currentSearchPattern = pattern;

    if (proxyModel != nullptr) { proxyModel->setSearchPattern(pattern); }

    autoSelectBestMatchingPage();

    if (currentlySelectedPage != nullptr) {
        currentlySelectedPage->highlight(pattern);
    }

    logger->trace("User changed settings search pattern to {} ",
                  pattern.toStdString());
}

void ShowSettingsDialog::collectVisiblePages(
    const QModelIndex& proxyParent,
    std::vector<std::pair<QModelIndex, SettingsPagePtr>>& out) const
{
    const auto rows = proxyModel->rowCount(proxyParent);
    for (int row = 0; row < rows; ++row) {
        const auto proxyIndex = proxyModel->index(row, 0, proxyParent);

        if (auto page = treeModel->findCorrespondingSettingsPage(
                mapToSourceIndex(proxyIndex))) {
            out.emplace_back(proxyIndex, std::move(page));
        }

        collectVisiblePages(proxyIndex, out);
    }
}

bool ShowSettingsDialog::autoSelectBestMatchingPage()
{
    if (proxyModel == nullptr || treeModel == nullptr) { return false; }

    const auto words = tokenizeSearchPattern(m_currentSearchPattern);
    if (words.isEmpty()) { return false; }

    std::vector<std::pair<QModelIndex, SettingsPagePtr>> pages;
    collectVisiblePages(QModelIndex(), pages);

    std::vector<double> scores;
    scores.reserve(pages.size());
    std::optional<std::size_t> currentPage;
    for (std::size_t i = 0; i < pages.size(); ++i) {
        scores.push_back(pages[i].second->score(words));
        if (pages[i].second == currentlySelectedPage) { currentPage = i; }
    }

    const auto best = SettingsPageRanker::bestPage(scores, currentPage);
    if (!best.has_value()) { return false; }

    const auto& bestIndex = pages.at(*best).first;
    if (!bestIndex.isValid()) { return false; }

    if (const auto view = settingsDialog.lock(); view != nullptr) {
        view->setSelectedGroupIndex(bestIndex);
        return true;
    }
    return false;
}

void ShowSettingsDialog::commitCurrentSearchPattern()
{
    searchHistory.commit(m_currentSearchPattern);

    // Keep the on-demand history dropdown in sync so a repeat within the same
    // session reflects the updated most-recent-first order.
    if (const auto d = settingsDialog.lock(); d != nullptr) {
        d->setSearchHistory(searchHistory.entries());
    }
}

QModelIndex ShowSettingsDialog::mapToSourceIndex(const QModelIndex& index) const
{
    if (proxyModel != nullptr && index.model() == proxyModel.get()) {
        return proxyModel->mapToSource(index);
    }
    return index;
}

QModelIndex ShowSettingsDialog::mapFromSourceIndex(
    const QModelIndex& sourceIndex) const
{
    if (proxyModel != nullptr && sourceIndex.isValid()) {
        return proxyModel->mapFromSource(sourceIndex);
    }
    return sourceIndex;
}

const QString& ShowSettingsDialog::currentSearchPattern() const
{
    return m_currentSearchPattern;
}

void ShowSettingsDialog::checkTreeModelIsInitialized() const
{
    if (treeModel == nullptr) {
        constexpr auto message{
            "ShowSettingsDialog: Tree Model is nullptr. This can only happen, "
            "if changeSelectedPage() was triggered before the user requested "
            "the dialog to show"};
        logger->critical(message);
        throw std::logic_error(message);
    }
}

void ShowSettingsDialog::clearSelectedPage()
{
    currentlySelectedPage = nullptr;
    m_selectedGroup.clear();

    if (const auto view = settingsDialog.lock(); view != nullptr) {
        showEmptyPageWidget();
        view->showResetLabel(false);
        view->enableHelpButton(false);
        view->setHelpTopic(HelpTopicId{});
    }
}

bool ShowSettingsDialog::isHelpActive() const
{
    return m_helpUseCase != nullptr && m_helpUseCase->isHelpActive();
}

bool ShowSettingsDialog::isHelpAvailableForCurrentPage() const
{
    return m_helpUseCase != nullptr && currentlySelectedPage != nullptr &&
           m_helpUseCase->isHelpAvailable(currentlySelectedPage->helpTopicId());
}

QList<QKeySequence> ShowSettingsDialog::contextHelpShortcuts() const
{
    if (m_actionRegistry == nullptr) { return {}; }

    const auto& actions = m_actionRegistry->actions();
    const auto it = actions.find(constants::CONSTANTS().HELP_CONTEXT_HELP);
    if (it == actions.end() || it->second.action.isNull()) { return {}; }

    // A key removed in the Keymap is stored as one empty sequence.
    auto keys = it->second.getActiveKeySequences();
    keys.removeIf([](const QKeySequence& key) { return key.isEmpty(); });
    return keys;
}

void ShowSettingsDialog::showHelpForCurrentPage()
{
    if (!isHelpAvailableForCurrentPage()) { return; }

    m_helpUseCase->showHelp(currentlySelectedPage->helpTopicId());
}

void ShowSettingsDialog::showContextHelp(const HelpTopicId& resolvedTopic)
{
    if (m_helpUseCase == nullptr) { return; }

    m_helpUseCase->showContextHelp(resolvedTopic);
}

void ShowSettingsDialog::updateDisplayName(
    const QModelIndex& selectedIndex) const
{
    // selectedIndex may not belong to treeModel (tests exercise this with a
    // throwaway model built from the same registry), so the ancestor chain
    // is walked via QModelIndex::parent() - safe, since it stays within
    // selectedIndex's own model - and each row is replayed against treeModel
    // to resolve the translated title, mirroring how the row/parent pair was
    // already re-resolved against treeModel before this fix.
    std::vector<int> rows;
    for (auto index = selectedIndex; index.isValid(); index = index.parent()) {
        rows.push_back(index.row());
    }
    std::ranges::reverse(rows);

    QStringList segments;
    QModelIndex mappedIndex;
    for (const auto row : rows) {
        mappedIndex = treeModel->index(row, 0, mappedIndex);
        segments << treeModel->data(mappedIndex, Qt::DisplayRole).toString();
    }
    const auto completeGroupString{segments.join(" > ").toStdString()};

    logger->trace("User changed settings page to {} ", completeGroupString);

    if (const auto d = settingsDialog.lock(); d != nullptr) {
        d->setSelectedPageDisplayName(completeGroupString);
    }
}

void ShowSettingsDialog::showSelectedPageWidget(QWidget* widget) const
{
    if (const auto d = settingsDialog.lock(); d != nullptr) {
        d->showSelectedPageWidget(widget);
    }
}

void ShowSettingsDialog::showEmptyPageWidget() const
{
    if (const auto d = settingsDialog.lock(); d != nullptr) {
        d->showEmptyPageWidget();
    }
}

void ShowSettingsDialog::anyGuiElementHasChanged()
{
    if (const auto d = settingsDialog.lock();
        d != nullptr && currentlySelectedPage != nullptr) {
        d->showResetLabel(currentlySelectedPage->isModified());
        updateApplyButton();

        // Editing a control clears the current page's search highlight and
        // dimming so stale highlighting does not linger over a page the user
        // is actively changing. The search text and the filtered tree are
        // left untouched - only this page's visual highlight is reset.
        currentlySelectedPage->highlight("");
    }
}

void ShowSettingsDialog::resetCurrentPage()
{
    if (currentlySelectedPage != nullptr) {
        (*currentlySelectedPage).reset();
        anyGuiElementHasChanged();
    }
}

void ShowSettingsDialog::updateApplyButton() const
{
    if (const auto d = settingsDialog.lock(); d != nullptr) {
        const auto pages = pagesSnapshot();
        d->enableApplyButton(std::ranges::any_of(
            pages, [](const auto& p) { return p->isModified(); }));
    }
}

aide::core::SettingsPageList ShowSettingsDialog::pagesSnapshot() const
{
    return m_registry.settingsPages();
}

bool ShowSettingsDialog::isRegistered(const SettingsPagePtr& page) const
{
    return std::ranges::find(m_registry.settingsPages(), page) !=
           m_registry.settingsPages().end();
}

void ShowSettingsDialog::prepareForDisplay(const SettingsPagePtr& page)
{
    (*page).reset();
    page->widget()->setVisible(false);
}

void ShowSettingsDialog::onPageAdded(const SettingsPagePtr& page)
{
    if (!m_dialogIsOpen || treeModel == nullptr) { return; }

    prepareForDisplay(page);

    refreshTree(m_selectedGroup);
}

void ShowSettingsDialog::onPageRemoved(const SettingsPagePtr& page)
{
    const auto previousSelection = m_selectedGroup;

    // Releases the page's widget from the dialog, also while it is closed.
    if (page == currentlySelectedPage) { clearSelectedPage(); }

    if (!m_dialogIsOpen || treeModel == nullptr) { return; }

    refreshTree(previousSelection);
    updateApplyButton();
}

void ShowSettingsDialog::refreshTree(const QString& previousSelection)
{
    const auto previousOrder = treeModel->groupNamesInTreeOrder();

    // Resetting the model clears the view's selection without notifying.
    treeModel->rebuild();

    if (previousSelection.isEmpty()) { return; }

    const auto target = selectableNeighbour(previousSelection, previousOrder);
    if (!target.isValid()) {
        clearSelectedPage();
        return;
    }

    if (const auto view = settingsDialog.lock(); view != nullptr) {
        view->setSelectedGroupIndex(target);
    }
}

QModelIndex ShowSettingsDialog::selectableNeighbour(
    const QString& previousSelection, const QStringList& previousOrder) const
{
    if (auto index = selectableIndexOf(previousSelection); index.isValid()) {
        return index;
    }

    const auto position = previousOrder.indexOf(previousSelection);
    if (position < 0) { return {}; }

    for (auto i = position + 1; i < previousOrder.size(); ++i) {
        if (auto index = selectableIndexOf(previousOrder.at(i));
            index.isValid()) {
            return index;
        }
    }
    for (auto i = position - 1; i >= 0; --i) {
        if (auto index = selectableIndexOf(previousOrder.at(i));
            index.isValid()) {
            return index;
        }
    }
    return {};
}

QModelIndex ShowSettingsDialog::selectableIndexOf(
    const QString& groupName) const
{
    // Mapped to the proxy, so pages hidden by the search are skipped.
    return mapFromSourceIndex(treeModel->recursivelyFindSelectedTreeItemIndex(
        groupName, QModelIndex()));
}

void ShowSettingsDialog::resetModifiedSettingsPages() const
{
    for (const auto& page : pagesSnapshot()) {
        if (page->isModified() && isRegistered(page)) { (*page).reset(); }
    }
}

void ShowSettingsDialog::applyModifiedSettingsPages()
{
    // The Plugins page last: applying it can stop a plugin, whose own page
    // must have been saved before it disappears.
    auto pages = pagesSnapshot();
    std::ranges::stable_partition(pages, [](const auto& page) {
        return page->group() != constants::CONSTANTS().SETTINGS_PLUGINS;
    });
    for (const auto& page : pages) {
        // A page removed by an earlier page's apply() is skipped: its owner
        // (e.g. a stopped plugin) may no longer expect calls.
        if (page->isModified() && isRegistered(page)) {
            page->apply();
            if (page == currentlySelectedPage) { anyGuiElementHasChanged(); }
        }
    }
}
