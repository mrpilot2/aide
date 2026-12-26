#include "crashhandler.hpp"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QString>

#include <client/crash_report_database.h>
#include <client/crashpad_client.h>
#include <client/settings.h>

#ifdef Q_OS_LINUX
#include <array>
#include <csignal>
#include <cstddef>
#endif

#include <aide/logger/log_helper_macros.hpp>

#include "debugger.hpp"

namespace
{
    // AIDE_SANITIZER_BUILD covers aIDE's own sanitizer options, the compiler's
    // macros those a client sets itself. The undefined behaviour sanitizer has
    // no usable macro: aIDE's hardening uses its minimal runtime in every
    // build.
#if defined(AIDE_SANITIZER_BUILD) || defined(__SANITIZE_ADDRESS__) ||          \
    defined(__SANITIZE_THREAD__)
    constexpr bool sanitizerBuild{true};
#elif defined(__has_feature)
#if __has_feature(address_sanitizer) || __has_feature(thread_sanitizer) ||     \
    __has_feature(memory_sanitizer)
    constexpr bool sanitizerBuild{true};
#else
    constexpr bool sanitizerBuild{false};
#endif
#else
    constexpr bool sanitizerBuild{false};
#endif

#ifdef Q_OS_LINUX
    /// Gives this thread a signal stack that is large enough for Crashpad's
    /// signal handler. Crashpad's own has 8 KiB, but the handler puts up to
    /// three messages of 4 KiB each on it, depending on what the compiler
    /// inlines. When they don't fit, the application dies without a report.
    /// Crashpad keeps a signal stack that is larger than its own.
    bool provideSignalStack()
    {
        constexpr std::size_t size{64UL * 1024UL};
        alignas(std::max_align_t) static std::array<std::byte, size> memory;

        stack_t current{};
        if (sigaltstack(nullptr, &current) == 0 &&
            (current.ss_flags & SS_DISABLE) == 0 && current.ss_size >= size) {
            return true;
        }
        stack_t stack{};
        stack.ss_sp   = memory.data();
        stack.ss_size = memory.size();
        return sigaltstack(&stack, nullptr) == 0;
    }
#endif

    base::FilePath toFilePath(const QString& path)
    {
#ifdef Q_OS_WIN
        return base::FilePath(QDir::toNativeSeparators(path).toStdWString());
#else
        return base::FilePath(QFile::encodeName(path).toStdString());
#endif
    }

    /// Why the crash handler has to stay off; empty if it can start.
    QString reasonToStayOff()
    {
        if (sanitizerBuild) {
            return QStringLiteral("this is a sanitizer build");
        }
        if (qEnvironmentVariable("AIDE_DISABLE_CRASH_HANDLER") == "1") {
            return QStringLiteral("AIDE_DISABLE_CRASH_HANDLER is set");
        }
        if (aide::crashhandler::isDebuggerAttached()) {
            return QStringLiteral("a debugger is attached");
        }
        return {};
    }

    /// The program @p name next to the application; empty if there is none.
    QString findProgram(const QString& name)
    {
        return QStandardPaths::findExecutable(
            name, {QCoreApplication::applicationDirPath()});
    }

    /// Crashpad starts the Crash Reporter only when uploads are enabled.
    /// Nothing is uploaded, because there is no upload URL.
    bool enableCrashReporter(const base::FilePath& databasePath)
    {
        const auto database =
            crashpad::CrashReportDatabase::Initialize(databasePath);
        return database != nullptr && database->GetSettings() != nullptr &&
               database->GetSettings()->SetUploadsEnabled(true);
    }

    /// Returns why it failed; empty if the crash handler has started.
    QString startCrashpad()
    {
        const QString handlerName{QStringLiteral("crashpad_handler")};
        const QString crashReporterName{QStringLiteral("aide_crash_reporter")};
        const auto handler       = findProgram(handlerName);
        const auto crashReporter = findProgram(crashReporterName);
        if (handler.isEmpty() || crashReporter.isEmpty()) {
            return (handler.isEmpty() ? handlerName : crashReporterName) +
                   QStringLiteral(" is missing next to the application");
        }

        const QDir folder{QStandardPaths::writableLocation(
                              QStandardPaths::AppLocalDataLocation) +
                          "/crashes"};
        const auto database = toFilePath(folder.filePath("crashpad"));
        if (!folder.mkpath(".") || !enableCrashReporter(database)) {
            return QStringLiteral("can't write to ") + folder.path();
        }

        // Crashpad appends to the crash file, so every run needs its own.
        const auto crashFile =
            folder.filePath(QStringLiteral("%1-%2.crash")
                                .arg(QDateTime::currentMSecsSinceEpoch())
                                .arg(QCoreApplication::applicationPid()));

#ifdef Q_OS_LINUX
        if (!provideSignalStack()) {
            return QStringLiteral("can't set up a signal stack");
        }
#endif

        const base::FilePath noMetrics;
        const base::FilePath noScreenshot;
        const std::string noUrl;
        const std::string noProxy;
        constexpr bool restartable{true};
        constexpr bool asynchronousStart{false};
        constexpr bool waitForUpload{false};
        // Crashpad's handler and the signal handlers outlive this object.
        crashpad::CrashpadClient client;
        if (!client.StartHandler(toFilePath(handler), database, noMetrics,
                                 noUrl, noProxy, {}, {}, restartable,
                                 asynchronousStart, {}, noScreenshot,
                                 waitForUpload, toFilePath(crashReporter),
                                 toFilePath(crashFile))) {
            return handlerName + QStringLiteral(" doesn't start");
        }
        return {};
    }
} // namespace

void aide::crashhandler::start()
{
    if (const auto reason = reasonToStayOff(); !reason.isEmpty()) {
        AIDE_LOG_INFO("The crash handler is off: {}", reason.toStdString())
        return;
    }
    if (const auto problem = startCrashpad(); !problem.isEmpty()) {
        AIDE_LOG_WARN("The crash handler is off: {}", problem.toStdString())
    }
}
