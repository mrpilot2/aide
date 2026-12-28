#ifndef AIDE_CRASH_FILE_HPP
#define AIDE_CRASH_FILE_HPP

#include <variant>
#include <vector>

#include <QByteArrayView>
#include <QString>

namespace aide::crashreporter
{
    struct StackFrame
    {
        quint64 address{};
        QString function; ///< Empty if the library doesn't provide its name.
        QString library;  ///< File name; empty outside of every library.
        quint64 offset{}; ///< Into the library.
        QString buildId;  ///< Of the library; empty if it has none.
    };

    /// The innermost function call comes first.
    using StackTrace = std::vector<StackFrame>;

    struct UnreadableCrashFile
    {
        QString reason;
    };

    /**
     * @brief Reads the stack trace of the crashing thread from the content of a
     * crash file, which Crashpad's handler writes after a Crash.
     *
     * The file holds one line of JSON followed by a minidump with stack traces
     * in it. @p content may be damaged in any way.
     */
    [[nodiscard]] std::variant<StackTrace, UnreadableCrashFile> readStackTrace(
        QByteArrayView content);

    /// One line per frame.
    [[nodiscard]] QString toText(const StackTrace& stackTrace);
} // namespace aide::crashreporter

#endif // AIDE_CRASH_FILE_HPP
