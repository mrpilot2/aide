#ifndef AIDE_SHOW_SETTINGS_DIALOG_HPP
#define AIDE_SHOW_SETTINGS_DIALOG_HPP

#include <utility>
#include <vector>

#include <QKeySequence>
#include <QList>
#include <QModelIndex>
#include <QObject>
#include <QString>
#include <QStringList>

#include <aide/actionregistryinterface.hpp>
#include <aide/loggerinterface.hpp>
#include <aide/settings/settingspage.hpp>
#include <aide/settings/settingspageregistry.hpp>

#include "help/showhelpusecase.hpp"
#include "searchhistory.hpp"
#include "settingsdialogchangepagecontroller.hpp"
#include "settingsdialoggeometryandstate.hpp"
#include "settingsdialoginterface.hpp"
#include "settingspagefilterproxymodel.hpp"
#include "settingspagegrouptreemodel.hpp"
#include "settingspageranker.hpp"
#include "showsettingsdialogcontroller.hpp"

namespace aide::core
{
    class ShowSettingsDialog
        : public ShowSettingsDialogController
        , public SettingsDialogChangePageController
    {
    public:
        // With a help use case (it must outlive this object), the dialog's
        // Help button opens the selected page's Help Topic. Without one, the
        // button stays hidden.
        //
        // With an action registry, each time the dialog opens it gets its own
        // Context Help shortcut with the current Keymap keys of
        // HELP_CONTEXT_HELP. Without one, or while that action is not
        // registered (help inactive), the dialog gets no such shortcut.
        ShowSettingsDialog(SettingsDialogWeakPtr dialog,
                           SettingsPageRegistry& registry,
                           SettingsInterface& settings,
                           LoggerPtr loggerInterface,
                           const ShowHelpUseCase* helpUseCase        = nullptr,
                           ActionRegistryInterfacePtr actionRegistry = nullptr);

        void showSettingsDialog() override;

        void showSettingsDialog(
            const aide::HierarchicalId& selectedGroup) override;

        void changeSelectedPage(const QItemSelection& selected,
                                const QItemSelection& deselected) override;

        void searchPatternChanged(const QString& pattern) override;

        void commitCurrentSearchPattern() override;

        [[nodiscard]] const QString& currentSearchPattern() const;

        void anyGuiElementHasChanged() override;

        void resetCurrentPage() override;

        void applyModifiedSettingsPages() override;

        void showHelpForCurrentPage() override;

        void showContextHelp(const HelpTopicId& resolvedTopic) override;

    private:
        // Shared implementation for both overloads above; nullptr means "use
        // the persisted last-selected page", matching the original no-arg
        // behavior.
        void showSettingsDialog(
            const aide::HierarchicalId* explicitlySelectedGroup);

        [[nodiscard]] QList<QKeySequence> contextHelpShortcuts() const;

        void checkTreeModelIsInitialized() const;

        bool autoSelectBestMatchingPage();

        void collectVisiblePages(
            const QModelIndex& proxyParent,
            std::vector<std::pair<QModelIndex, SettingsPagePtr>>& out) const;

        void clearSelectedPage();

        [[nodiscard]] bool isHelpActive() const;

        [[nodiscard]] bool isHelpAvailableForCurrentPage() const;

        void updateDisplayName(const QModelIndex& selectedIndex) const;

        void showSelectedPageWidget(QWidget* widget) const;

        void showEmptyPageWidget() const;

        void resetModifiedSettingsPages() const;

        // A copy of the registry's pages, so a page removed while iterating
        // (e.g. by another page's apply()) cannot invalidate the iteration.
        [[nodiscard]] SettingsPageList pagesSnapshot() const;

        [[nodiscard]] bool isRegistered(const SettingsPagePtr& page) const;

        // Resets \p page and hides its widget until it is selected.
        static void prepareForDisplay(const SettingsPagePtr& page);

        void updateApplyButton() const;

        void onPageAdded(const SettingsPagePtr& page);

        void onPageRemoved(const SettingsPagePtr& page);

        // Rebuilds the open dialog's page tree and selects
        // \p previousSelection again or, if it is gone, its nearest
        // remaining neighbour.
        void refreshTree(const QString& previousSelection);

        [[nodiscard]] QModelIndex selectableNeighbour(
            const QString& previousSelection,
            const QStringList& previousOrder) const;

        [[nodiscard]] QModelIndex selectableIndexOf(
            const QString& groupName) const;

        [[nodiscard]] QModelIndex mapToSourceIndex(
            const QModelIndex& index) const;

        [[nodiscard]] QModelIndex mapFromSourceIndex(
            const QModelIndex& sourceIndex) const;

        SettingsPageRegistry& m_registry;
        SettingsDialogWeakPtr settingsDialog;
        std::shared_ptr<SettingsPageGroupTreeModel> treeModel;
        std::shared_ptr<SettingsPageFilterProxyModel> proxyModel;

        const LoggerPtr logger;
        const ShowHelpUseCase* m_helpUseCase;
        const ActionRegistryInterfacePtr m_actionRegistry;
        SettingsPagePtr currentlySelectedPage{nullptr};

        // Complete group name of the selected tree item; empty if none.
        QString m_selectedGroup;

        bool m_dialogIsOpen{false};

        QString m_currentSearchPattern;

        SettingsDialogGeometryAndState saveGeometryAndState;

        SearchHistory searchHistory;

        // Context of the registry connections; declared last so they are
        // gone before any other member is destroyed.
        QObject m_registryConnections;
    };
} // namespace aide::core

#endif // AIDE_SHOW_SETTINGS_DIALOG_HPP
