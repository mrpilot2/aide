#ifndef AIDE_CRASH_RECOVERY_DIALOG_HPP
#define AIDE_CRASH_RECOVERY_DIALOG_HPP

#include <functional>
#include <vector>

#include <QDialog>

#include <aide/aidegui_export.h>
#include <aide/crashsuspect.hpp>

class QRadioButton;

namespace aide::gui
{
    /**
     * @brief aIDE's crash recovery dialog: names the Crash Suspects and asks
     * what to do with each of them.
     *
     * Each suspect has a group box `aide_crashSuspect_<Plugin ID>` with the
     * radio buttons `aide_disable` (checked), `aide_skip` and `aide_keep`; a
     * Required Plugin has no `aide_disable`, and `aide_skip` is checked. The
     * Help button is there only with a help function. Closing the dialog in
     * any way keeps the checked decisions.
     */
    class AIDEGUI_EXPORT CrashRecoveryDialog : public QDialog
    {
        Q_OBJECT

    public:
        /// @param showHelp opens the Help Page of the dialog; without it,
        /// there is no Help button.
        CrashRecoveryDialog(const std::vector<CrashSuspect>& suspects,
                            std::function<void()> showHelp,
                            QWidget* parent = nullptr);

        /// The checked decisions, in the order of the suspects.
        [[nodiscard]] std::vector<CrashDecision> decisions() const;

        /// Shows the dialog modally and returns the decisions.
        [[nodiscard]] static std::vector<CrashDecision> ask(
            const std::vector<CrashSuspect>& suspects,
            std::function<void()> showHelp, QWidget* parent);

    private:
        struct Choice
        {
            QRadioButton* disable{nullptr};
            QRadioButton* skip{nullptr};
        };

        void addSuspect(const CrashSuspect& suspect);

        std::vector<Choice> m_choices;
    };
} // namespace aide::gui

#endif // AIDE_CRASH_RECOVERY_DIALOG_HPP
