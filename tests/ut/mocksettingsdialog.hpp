#ifndef AIDE_MOCK_SETTINGS_DIALOG_HPP
#define AIDE_MOCK_SETTINGS_DIALOG_HPP

#include <functional>
#include <memory>

#include <QKeySequence>
#include <QList>
#include <QModelIndex>
#include <QStringList>

#include <aide/helptopicid.hpp>

#include "mainwindow/userselection.hpp"
#include "settings/settingsdialogchangepagecontroller.hpp"
#include "settings/settingsdialoginterface.hpp"
namespace aide::test
{
    class MockSettingsDialog : public aide::core::SettingsDialogInterface
    {
    public:
        aide::core::UserSelection executeDialog() override;

        [[nodiscard]] bool wasSettingsDialogExecuted() const;

        void setTreeModel(std::shared_ptr<QAbstractItemModel> model) override;

        void restoreGeometryAndState(
            core::SettingsDialogGeometryAndStateData data) override;

        void setSelectedGroupIndex(const QModelIndex& index) override;

        [[nodiscard]] const QModelIndex& getSelectedGroupIndex() const;

        [[nodiscard]] core::SettingsDialogGeometryAndStateData currentGeometry()
            const override;

        void setSelectedPageDisplayName(
            const std::string& displayName) override;

        [[nodiscard]] const std::string& displayName() const;

        void showSelectedPageWidget(QWidget* widget) override;

        void showEmptyPageWidget() override;

        void setSearchHistory(const QStringList& entries) override;

        [[nodiscard]] const QStringList& searchHistory() const;

        [[nodiscard]] QWidget* currentlyShownWidget() const;

        void showResetLabel(bool show) override;

        [[nodiscard]] bool isResetLabelVisible() const;

        void enableApplyButton(bool enable) override;

        [[nodiscard]] bool isApplyButtonEnabled() const;

        void showHelpButton(bool show) override;

        [[nodiscard]] bool isHelpButtonVisible() const;

        void enableHelpButton(bool enable) override;

        [[nodiscard]] bool isHelpButtonEnabled() const;

        void setHelpTopic(const HelpTopicId& topic) override;

        [[nodiscard]] const HelpTopicId& helpTopic() const;

        void setContextHelpShortcuts(
            const QList<QKeySequence>& shortcuts) override;

        [[nodiscard]] const QList<QKeySequence>& contextHelpShortcuts() const;

        void simulateUserAcceptsDialog(bool accept);

        // Runs \p action inside executeDialog(), i.e. while the dialog is
        // open.
        void simulateWhileOpen(std::function<void()> action);

        // Like the real dialog's tree view, reports each valid index passed
        // to setSelectedGroupIndex() to \p controller as the new selection.
        void forwardSelectionTo(
            core::SettingsDialogChangePageController& controller);

        [[nodiscard]] QAbstractItemModel* treeModel() const;

    private:
        std::function<void()> whileOpen;

        core::SettingsDialogChangePageController* selectionController{nullptr};

        std::shared_ptr<QAbstractItemModel> currentTreeModel;

        bool settingsDialogWasExecuted{false};

        std::string currentDisplayName;

        QWidget* settingsWidget{nullptr};

        bool resetLabelIsVisible{false};

        bool applyButtonIsEnabled{false};

        // Start out the opposite of what the real dialog shows initially,
        // so tests prove the use case sets the Help button state explicitly.
        bool helpButtonIsVisible{true};

        bool helpButtonIsEnabled{true};

        bool userShallAcceptDialog{false};

        // Start out non-empty, so tests prove the use case sets them.
        HelpTopicId currentHelpTopic{"unset"};

        QList<QKeySequence> currentContextHelpShortcuts{
            QKeySequence(Qt::Key_F35)};

        core::SettingsDialogGeometryAndStateData geometryAndStateData;

        QModelIndex selectedGroupIndex{QModelIndex()};

        QStringList searchHistoryEntries;
    };
} // namespace aide::test

#endif // AIDE_MOCK_SETTINGS_DIALOG_HPP
