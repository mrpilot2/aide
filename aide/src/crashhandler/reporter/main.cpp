// The Crash Reporter. Crashpad's handler starts it after a Crash with the path
// of the crash file as its only argument. It writes the stack trace of the
// crashing thread to a text file next to the crash file, and deletes the crash
// file, which holds raw memory of the application.
//
// For tests, the environment variable AIDE_CRASH_REPORTER_TEXT_FILE sets
// another path for the text file.

#include <cstdlib>
#include <variant>

#include <QByteArray>
#include <QCoreApplication>
#include <QFile>
#include <QSaveFile>
#include <QString>

#include "crashfile.hpp"

using aide::crashreporter::readStackTrace;
using aide::crashreporter::StackTrace;
using aide::crashreporter::toText;
using aide::crashreporter::UnreadableCrashFile;

namespace
{
    QString reportFor(QFile& crashFile)
    {
        if (!crashFile.open(QIODevice::ReadOnly)) {
            return "The crash file can't be opened: " +
                   crashFile.errorString() + "\n";
        }
        const auto content = crashFile.readAll();
        crashFile.close();

        const auto result = readStackTrace(content);
        if (const auto* error = std::get_if<UnreadableCrashFile>(&result)) {
            return error->reason + "\n";
        }
        return "Stack trace of the crashing thread:\n" +
               toText(std::get<StackTrace>(result));
    }

    bool save(const QString& report, const QString& path)
    {
        QSaveFile file{path};
        return file.open(QIODevice::WriteOnly) &&
               file.write(report.toUtf8()) >= 0 && file.commit();
    }
} // namespace

int main(int argc, char* argv[])
{
    const QCoreApplication application{argc, argv};
    const auto arguments = QCoreApplication::arguments();
    if (arguments.size() != 2) {
        qCritical("Usage: aide_crash_reporter <crash file>");
        return EXIT_FAILURE;
    }

    QFile crashFile{arguments.at(1)};
    const auto reportPath = qEnvironmentVariable(
        "AIDE_CRASH_REPORTER_TEXT_FILE", crashFile.fileName() + ".txt");
    const auto saved = save(reportFor(crashFile), reportPath);
    if (!saved) { qCritical("Can't write %s", qUtf8Printable(reportPath)); }
    const auto removed = crashFile.remove();
    return saved && removed ? EXIT_SUCCESS : EXIT_FAILURE;
}
