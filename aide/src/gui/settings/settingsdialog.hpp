#ifndef AIDE_SETTINGS_DIALOG_HPP
#define AIDE_SETTINGS_DIALOG_HPP

#include <memory>

#include <QDialog>
#include <QList>
#include <QStringList>

#include "mainwindow/userselection.hpp"
#include "settings/settingsdialoginterface.hpp"
#include "settingsdialogcontroller.hpp"

namespace Ui
{
    class SettingsDialog;
} // namespace Ui

class QAction;
class QWidget;

namespace aide::gui
{
    class SettingsDialog
        : public QDialog
        , public aide::core::SettingsDialogInterface
    {
    public:
        explicit SettingsDialog(QWidget* parent = nullptr);
        ~SettingsDialog() override;
        SettingsDialog(const SettingsDialog&)            = delete;
        SettingsDialog& operator=(const SettingsDialog&) = delete;
        SettingsDialog(SettingsDialog&&)                 = delete;
        SettingsDialog& operator=(SettingsDialog&&)      = delete;

        void setController(SettingsDialogControllerPtr controller);

        void setTreeModel(std::shared_ptr<QAbstractItemModel> model) override;

        void restoreGeometryAndState(
            aide::core::SettingsDialogGeometryAndStateData geometryAndStateData)
            override;

        void setSelectedGroupIndex(const QModelIndex& index) override;

        [[nodiscard]] aide::core::SettingsDialogGeometryAndStateData
        currentGeometry() const override;

        aide::core::UserSelection executeDialog() override;

        void setSelectedPageDisplayName(
            const std::string& displayName) override;

        void showSelectedPageWidget(QWidget* widget) override;

        void showEmptyPageWidget() override;

        void setSearchHistory(const QStringList& entries) override;

        void showResetLabel(bool show) override;

        void enableApplyButton(bool enable) override;

        void showHelpButton(bool show) override;

        void enableHelpButton(bool enable) override;

        void setHelpTopic(const HelpTopicId& topic) override;

        void setContextHelpShortcuts(
            const QList<QKeySequence>& shortcuts) override;

    private:
        void connectSignals();

        void installChangeDetector(QObject* widget) const;

        void unInstallChangeDetector(QObject* widget) const;

        // A model reset collapses the tree; these keep the expanded groups,
        // identified by their display path.
        void rememberExpandedGroups();

        void restoreExpandedGroups();

        void collectExpandedGroups(const QModelIndex& parent,
                                   const QStringList& parentPath);

        void expandRememberedGroups(const QModelIndex& parent,
                                    const QStringList& parentPath);

        QList<QStringList> m_expandedGroups;

        std::unique_ptr<Ui::SettingsDialog> ui;

        SettingsDialogControllerPtr settingsController;

        // The dialog's own Context Help shortcut; no keys while help is
        // inactive.
        QAction* m_contextHelpAction;
    };

} // namespace aide::gui

#endif // AIDE_SETTINGS_DIALOG_HPP
