#ifndef AIDE_TOOL_WINDOW_LAYOUT_NAME_DIALOG_HPP
#define AIDE_TOOL_WINDOW_LAYOUT_NAME_DIALOG_HPP

#include <QCoreApplication>
#include <QPointer>
#include <QWidget>

#include "toolwindows/toolwindowlayoutnameprompt.hpp"

namespace aide::gui
{
    /**
     * @brief Asks for a Tool Window Layout name in a modal dialog over
     * @p parent.
     *
     * The dialog's line edit is `aide_layoutName`, the text that says why a
     * name can't be used is `aide_layoutNameProblem`; OK is disabled while
     * there is such a problem.
     */
    class ToolWindowLayoutNameDialog : public core::ToolWindowLayoutNamePrompt
    {
        Q_DECLARE_TR_FUNCTIONS(aide::gui::ToolWindowLayoutNameDialog)
    public:
        explicit ToolWindowLayoutNameDialog(QWidget* parent);

        [[nodiscard]] std::optional<QString> askForName(
            const QString& title, const QString& initialName,
            const Validator& validate) override;

    private:
        QPointer<QWidget> m_parent;
    };
} // namespace aide::gui

#endif // AIDE_TOOL_WINDOW_LAYOUT_NAME_DIALOG_HPP
