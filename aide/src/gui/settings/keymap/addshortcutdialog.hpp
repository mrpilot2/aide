
#ifndef AIDE_ADD_SHORTCUT_DIALOG_HPP
#define AIDE_ADD_SHORTCUT_DIALOG_HPP

#include <memory>

#include <QDialog>

namespace Ui
{
    class AddShortcutDialog;
} // namespace Ui

namespace aide::gui
{
    class AddShortcutDialog : public QDialog
    {
    public:
        explicit AddShortcutDialog(QWidget* parent = nullptr);
        ~AddShortcutDialog() override;

        AddShortcutDialog(const AddShortcutDialog&)            = delete;
        AddShortcutDialog& operator=(const AddShortcutDialog&) = delete;
        AddShortcutDialog(AddShortcutDialog&&)                 = delete;
        AddShortcutDialog& operator=(AddShortcutDialog&&)      = delete;

        void setAssignedActionDescription(const QString& text) const;

        [[nodiscard]] QKeySequence userSelectedKeySequence() const;

    private:
        std::unique_ptr<Ui::AddShortcutDialog> ui;
    };
} // namespace aide::gui

#endif // AIDE_ADD_SHORTCUT_DIALOG_HPP
