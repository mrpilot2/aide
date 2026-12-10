#ifndef AIDE_TOOL_WINDOW_LAYOUT_NAME_PROMPT_HPP
#define AIDE_TOOL_WINDOW_LAYOUT_NAME_PROMPT_HPP

#include <functional>
#include <optional>

#include <QString>

namespace aide::core
{
    /**
     * @brief Asks the user for the name of a Tool Window Layout; implemented
     * by a dialog in gui/.
     */
    class ToolWindowLayoutNamePrompt
    {
    public:
        /// Why a name can't be used, or an empty string if it can.
        using Validator = std::function<QString(const QString&)>;

        ToolWindowLayoutNamePrompt()                                  = default;
        virtual ~ToolWindowLayoutNamePrompt()                         = default;
        ToolWindowLayoutNamePrompt(const ToolWindowLayoutNamePrompt&) = delete;
        ToolWindowLayoutNamePrompt& operator=(
            const ToolWindowLayoutNamePrompt&)                   = delete;
        ToolWindowLayoutNamePrompt(ToolWindowLayoutNamePrompt&&) = delete;
        ToolWindowLayoutNamePrompt& operator=(ToolWindowLayoutNamePrompt&&) =
            delete;

        /**
         * @brief Asks for a name, starting with @p initialName.
         *
         * The user can only confirm a name @p validate has no objection to.
         * @return the confirmed name, or nothing if the user cancelled.
         */
        [[nodiscard]] virtual std::optional<QString> askForName(
            const QString& title, const QString& initialName,
            const Validator& validate) = 0;
    };
} // namespace aide::core

#endif // AIDE_TOOL_WINDOW_LAYOUT_NAME_PROMPT_HPP
