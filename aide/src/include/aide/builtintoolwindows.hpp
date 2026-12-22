#ifndef AIDE_BUILT_IN_TOOL_WINDOWS_HPP
#define AIDE_BUILT_IN_TOOL_WINDOWS_HPP

#include <memory>
#include <optional>

#include <QKeySequence>

#include <aide/aidecore_export.h>
#include <aide/helptopicid.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/toolwindowdescriptor.hpp>

namespace aide
{
    /**
     * @brief How the client places one of aIDE's built-in Tool Windows,
     * passed to its enable call on Application (for example
     * Application::enableNotificationsToolWindow()).
     *
     * Every option is optional; an option left unset keeps that built-in's
     * own default. Built-in Tool Windows have no default shortcut, so the
     * client picks one that doesn't clash with its own:
     *
     * @code
     * app.enableNotificationsToolWindow(
     *     aide::BuiltInToolWindowOptions{}.setDefaultShortcut(
     *         QKeySequence(Qt::ALT | Qt::Key_2)));
     * @endcode
     *
     * Like ToolWindowDescriptor it is a copyable value with a private
     * implementation, so new options can be added without breaking clients.
     */
    class AIDECORE_EXPORT BuiltInToolWindowOptions
    {
    public:
        BuiltInToolWindowOptions();
        ~BuiltInToolWindowOptions();

        BuiltInToolWindowOptions(const BuiltInToolWindowOptions& other);
        BuiltInToolWindowOptions& operator=(
            const BuiltInToolWindowOptions& other);
        BuiltInToolWindowOptions(BuiltInToolWindowOptions&& other) noexcept;
        BuiltInToolWindowOptions& operator=(
            BuiltInToolWindowOptions&& other) noexcept;

        /// See ToolWindowDescriptor::setDefaultPlace().
        BuiltInToolWindowOptions& setDefaultPlace(ToolWindowAnchor anchor,
                                                  ToolWindowSplit split);

        /// See ToolWindowDescriptor::setInitiallyVisible().
        BuiltInToolWindowOptions& setInitiallyVisible(bool visible);

        /// See ToolWindowDescriptor::setInitialSize().
        BuiltInToolWindowOptions& setInitialSize(int size);

        /// See ToolWindowDescriptor::setDefaultShortcut().
        BuiltInToolWindowOptions& setDefaultShortcut(
            const QKeySequence& shortcut);

        /**
         * @brief @p descriptor with every option that is set applied to it;
         * the options that are not set keep the descriptor's values.
         */
        [[nodiscard]] ToolWindowDescriptor applyTo(
            ToolWindowDescriptor descriptor) const;

    private:
        class Impl;
        std::unique_ptr<Impl> m_impl;
    };

    /**
     * @brief Tool Window ID of the built-in Notifications Tool Window
     * (`Notifications`). Stable public API: layouts and the Keymap refer to
     * it, so clients must not register a Tool Window of their own under it.
     */
    [[nodiscard]] AIDECORE_EXPORT const HierarchicalId&
    notificationsToolWindowId();

    /**
     * @brief Help Topic of the built-in Notifications Tool Window
     * (`notifications-tool-window`). Stable public API.
     */
    [[nodiscard]] AIDECORE_EXPORT const HelpTopicId&
    notificationsToolWindowHelpTopic();

    /**
     * @brief Tool Window ID of the built-in Log Tool Window (`Log`). Stable
     * public API: layouts and the Keymap refer to it, so clients must not
     * register a Tool Window of their own under it.
     */
    [[nodiscard]] AIDECORE_EXPORT const HierarchicalId& logToolWindowId();

    /**
     * @brief Help Topic of the built-in Log Tool Window (`log-tool-window`).
     * Stable public API.
     */
    [[nodiscard]] AIDECORE_EXPORT const HelpTopicId& logToolWindowHelpTopic();
} // namespace aide

#endif // AIDE_BUILT_IN_TOOL_WINDOWS_HPP
