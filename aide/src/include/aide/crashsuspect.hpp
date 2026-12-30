#ifndef AIDE_CRASH_SUSPECT_HPP
#define AIDE_CRASH_SUSPECT_HPP

#include <cstdint>
#include <functional>
#include <vector>

#include <QDateTime>
#include <QString>
#include <QVersionNumber>

#include <aide/pluginid.hpp>

namespace aide
{
    /// The call into a Plugin's code that aIDE was making.
    enum class PluginEntryPoint : std::uint8_t
    {
        /// Loading its library and creating the plugin object.
        Load,
        /// PluginInterface::start().
        Start,
        /// PluginInterface::cannotStopReason().
        CannotStopQuery,
        /// PluginInterface::stop() and destroying the plugin object.
        Stop,
    };

    /**
     * @brief A Plugin whose code aIDE was running when the application last
     * closed unexpectedly.
     */
    struct CrashSuspect
    {
        PluginId id;
        /// Its name, for the user.
        QString name;
        /// The version that crashed, which is the installed one: aIDE asks
        /// about no other.
        QVersionNumber version;
        PluginEntryPoint entryPoint{PluginEntryPoint::Start};
        /// When aIDE called into it, in UTC.
        QDateTime time;
        /// Whether it is a Required Plugin, which can't be disabled.
        bool required{false};
    };

    /// What to do with a Crash Suspect.
    enum class CrashDecision : std::uint8_t
    {
        /// Saves "disabled" as its Enabled Choice. Not for a Required Plugin.
        Disable,
        /// Doesn't start it in this session: "Not running — Skipped after a
        /// crash", and its dependents don't run either.
        SkipThisTime,
        /// Starts it as usual.
        KeepEnabled,
    };

    /**
     * @brief Decides about the Crash Suspects instead of aIDE's dialog, see
     * ApplicationConfig::setCrashRecoveryHandler().
     *
     * Returns one decision per suspect, in the same order. A missing decision
     * counts as the default, Disable (SkipThisTime for a Required Plugin);
     * Disable for a Required Plugin counts as SkipThisTime.
     */
    using CrashRecoveryHandler = std::function<std::vector<CrashDecision>(
        const std::vector<CrashSuspect>&)>;
} // namespace aide

#endif // AIDE_CRASH_SUSPECT_HPP
