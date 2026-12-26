#include <chrono>
#include <cstdlib>
#include <string>
#include <thread>

#include <catch2/catch_test_macros.hpp>

#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QStringList>
#include <QTemporaryDir>

// AIDE_TEST_SANITIZER_BUILD mirrors the AIDE_ENABLE_SANITIZER_* options
// (tests/ut/CMakeLists.txt): a sanitizer build has no crash handler.
#ifdef AIDE_TEST_SANITIZER_BUILD
constexpr bool sanitizerBuild{true};
#else
constexpr bool sanitizerBuild{false};
#endif

namespace
{
    // The operating system may handle the Crash too (core dumps), which takes a
    // few seconds.
    constexpr std::chrono::seconds timeout{60};
    constexpr std::chrono::milliseconds pollInterval{20};

    // One run of crashingapplication.cpp with a home of its own.
    class CrashingApplication
    {
    public:
        CrashingApplication()
        {
            REQUIRE(m_home.isValid());
            setEnvironment("XDG_DATA_HOME", m_home.filePath("data"));
            setEnvironment("XDG_CACHE_HOME", m_home.filePath("cache"));
            setEnvironment("XDG_CONFIG_HOME", m_home.filePath("config"));
            setEnvironment("QT_QPA_PLATFORM", "offscreen");
            setEnvironment("AIDE_CRASH_REPORTER_TEXT_FILE", reportPath());
            m_environment.remove("AIDE_DISABLE_CRASH_HANDLER");
        }

        void setEnvironment(const QString& name, const QString& value)
        {
            m_environment.insert(name, value);
        }

        /// Returns once the application has ended.
        QProcess::ExitStatus run(const QStringList& arguments)
        {
            QProcess process;
            process.setProcessEnvironment(m_environment);
            process.start(AIDE_TEST_CRASHING_APPLICATION, arguments);
            const auto finished = process.waitForFinished(
                static_cast<int>(std::chrono::milliseconds(timeout).count()));
            INFO(process.readAll().toStdString());
            REQUIRE(finished);
            return process.exitStatus();
        }

        /// What the Crash Reporter has written; it runs on after the
        /// application has ended, so waits for it to delete the crash file.
        [[nodiscard]] QString report() const
        {
            QElapsedTimer timer;
            timer.start();
            while (!QFileInfo::exists(reportPath()) ||
                   !filesNamed("*.crash").isEmpty()) {
                if (timer.durationElapsed() > timeout) {
                    FAIL("The Crash Reporter did not finish");
                }
                std::this_thread::sleep_for(pollInterval);
            }
            QFile file{reportPath()};
            REQUIRE(file.open(QIODevice::ReadOnly));
            return QString::fromUtf8(file.readAll());
        }

        [[nodiscard]] QStringList filesNamed(const QString& pattern) const
        {
            QStringList files;
            QDirIterator iterator{m_home.path(),
                                  {pattern},
                                  QDir::Files | QDir::Hidden,
                                  QDirIterator::Subdirectories};
            while (iterator.hasNext()) {
                files.append(iterator.next());
            }
            return files;
        }

        [[nodiscard]] QString log() const
        {
            QString text;
            for (const auto& path : filesNamed("*.log")) {
                QFile file{path};
                REQUIRE(file.open(QIODevice::ReadOnly));
                text += QString::fromUtf8(file.readAll());
            }
            return text;
        }

        /// Starting the crash handler creates a folder for its files.
        [[nodiscard]] bool crashHandlerWasStarted() const
        {
            return QFileInfo::exists(
                m_home.filePath("data/aide_test/crashingapplication/crashes"));
        }

    private:
        [[nodiscard]] QString reportPath() const
        {
            return m_home.filePath("report.txt");
        }

        QTemporaryDir m_home;
        QProcessEnvironment m_environment{
            QProcessEnvironment::systemEnvironment()};
    };

    /// The lines of the stack trace after a Crash of @p application.
    QStringList framesAfterCrashOf(CrashingApplication& application)
    {
        if (sanitizerBuild) { SKIP("no crash handler in sanitizer builds"); }
        REQUIRE(application.run({"--crash"}) == QProcess::CrashExit);
        const auto report = application.report();
        UNSCOPED_INFO(report.toStdString());
        return report.split('\n').filter(QRegularExpression("^#"));
    }
} // namespace

TEST_CASE("A Crash leaves a stack trace from the crashing function outward")
{
    CrashingApplication application;

    const auto frames = framesAfterCrashOf(application);

    REQUIRE(frames.size() > 4);
    CHECK(frames.at(0).contains("readPageCount("));
    CHECK(frames.at(1).contains("openDocument("));
    CHECK(frames.at(2).contains("restoreSession("));
    CHECK(frames.at(3).contains("main"));
}

TEST_CASE("A Crash leaves library, offset and build ID of every frame")
{
    const QRegularExpression location{
        R"( in \S+ \+0x[0-9a-f]+ \(build ID [0-9a-f]{16,}\)$)"};
    CrashingApplication application;

    const auto frames = framesAfterCrashOf(application);

    REQUIRE_FALSE(frames.isEmpty());
    CHECK(frames.first().contains(" in crashingapplication +0x"));
    CHECK(frames.filter(location) == frames);
}

// A minidump holds raw memory. Crashpad's handler deletes its own copy only if
// it doesn't crash itself after starting the Crash Reporter (#351).
TEST_CASE("A Crash leaves no minidump")
{
    CrashingApplication application;

    framesAfterCrashOf(application);

    CHECK(application.filesNamed("*.dmp").isEmpty());
    CHECK(application.filesNamed("*.crash").isEmpty());
}

TEST_CASE("The crash handler starts with the application")
{
    CrashingApplication application;

    REQUIRE(application.run({}) == QProcess::NormalExit);

    // Except in sanitizer builds, whose own error reports it would replace.
    CHECK(application.crashHandlerWasStarted() != sanitizerBuild);
}

TEST_CASE("The crash handler stays off")
{
    CrashingApplication application;

    SECTION("when a debugger is attached")
    {
        REQUIRE(application.run({"--traced"}) == QProcess::NormalExit);
    }

    SECTION("when AIDE_DISABLE_CRASH_HANDLER is 1")
    {
        application.setEnvironment("AIDE_DISABLE_CRASH_HANDLER", "1");

        REQUIRE(application.run({}) == QProcess::NormalExit);
    }

    CHECK_FALSE(application.crashHandlerWasStarted());
    CHECK(application.log().contains("The crash handler is off"));
}

TEST_CASE("The Crash Reporter deletes the crash file")
{
    const QTemporaryDir folder;
    REQUIRE(folder.isValid());
    const auto crashFile = folder.filePath("1.crash");
    REQUIRE(QFile{crashFile}.open(QIODevice::WriteOnly));
    auto environment = QProcessEnvironment::systemEnvironment();
    environment.insert("AIDE_CRASH_REPORTER_TEXT_FILE",
                       folder.filePath("missing/report.txt"));
    QProcess reporter;
    reporter.setProcessEnvironment(environment);

    reporter.start(AIDE_TEST_CRASH_REPORTER, {crashFile});
    REQUIRE(reporter.waitForFinished());

    // Even though it couldn't write the report.
    CHECK(reporter.exitCode() == EXIT_FAILURE);
    CHECK_FALSE(QFileInfo::exists(crashFile));
}
