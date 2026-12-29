#ifndef AIDE_PLUGIN_INTERFACE_HPP
#define AIDE_PLUGIN_INTERFACE_HPP

#include <memory>
#include <optional>
#include <utility>

#include <QString>

namespace aide
{
    class PluginContext;

    /// Whether a Plugin started; if not, with the reason for the user.
    class [[nodiscard]] PluginStartResult
    {
    public:
        static PluginStartResult success() { return PluginStartResult{{}}; }

        /// @param reason why the Plugin can't run, as a text for the user.
        static PluginStartResult failure(QString reason)
        {
            return PluginStartResult{std::move(reason)};
        }

        [[nodiscard]] bool succeeded() const { return !m_failure.has_value(); }

        /// The reason passed to failure(); empty after success().
        [[nodiscard]] QString reason() const
        {
            return m_failure.value_or(QString{});
        }

    private:
        explicit PluginStartResult(std::optional<QString> failure)
            : m_failure{std::move(failure)}
        {}

        std::optional<QString> m_failure;
    };

    /**
     * @brief The class a Plugin implements; aide_add_plugin() names it in
     * CLASS. It needs a default constructor, but needn't be a QObject.
     *
     * aIDE calls everything here on the GUI thread, one Plugin at a time. An
     * exception thrown from the constructor, start() or stop() is caught and
     * the Plugin becomes "Failed". Do nothing noteworthy in the constructor:
     * aIDE is only available from start() on.
     */
    class PluginInterface
    {
    public:
        virtual ~PluginInterface() = default;

        /**
         * @brief Starts the Plugin.
         *
         * After a failure the Plugin object is destroyed without a call of
         * stop().
         * @param context stays valid until stop() returns.
         */
        virtual PluginStartResult start(PluginContext& context) = 0;

        /**
         * @brief Stops the Plugin, which is destroyed afterwards. Must finish
         * the Plugin's own threads before it returns.
         */
        virtual void stop() = 0;

        /**
         * @brief Why the Plugin can't stop now, e.g. because it is in the
         * middle of an operation it can't interrupt; nothing if it can.
         *
         * Asked before the user's Enabled Choice stops the Plugin, or
         * restarts it because an Optional Dependency was switched on or off.
         * A reason, or an exception, keeps it running until the next start
         * of the application; the reason is shown to the user. Not asked when
         * the application quits.
         */
        [[nodiscard]] virtual std::optional<QString> cannotStopReason()
        {
            return std::nullopt;
        }
    };

    using PluginPtr = std::unique_ptr<PluginInterface>;
} // namespace aide

#endif // AIDE_PLUGIN_INTERFACE_HPP
