#include <algorithm>
#include <array>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QProcess>
#include <QProcessEnvironment>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <QUuid>

#include "temporaryinstalllocation.hpp"

using aide::test::TemporaryInstallLocation;

namespace
{
    // What the crashing plugin ends the process with.
    constexpr int crashExitCode{86};
    constexpr int timeoutInMs{60000};

    struct Run
    {
        int exitCode{-1};
        QStringList lines;

        [[nodiscard]] bool has(const QString& line) const
        {
            return lines.contains(line);
        }

        [[nodiscard]] bool askedAboutSuspects() const
        {
            return std::ranges::any_of(lines, [](const QString& line) {
                return line.startsWith("suspect ");
            });
        }
    };

    // Runs aide_test_crash_host (see crashhost.cpp) with settings and crash
    // markers that last from one run to the next of one test.
    struct CrashHostFixture
    {
        CrashHostFixture()
        {
            REQUIRE(settings.isValid());
            location.install("test.crashing");
        }

        CrashHostFixture(const CrashHostFixture&)            = delete;
        CrashHostFixture& operator=(const CrashHostFixture&) = delete;
        CrashHostFixture(CrashHostFixture&&)                 = delete;
        CrashHostFixture& operator=(CrashHostFixture&&)      = delete;

        ~CrashHostFixture()
        {
            if (!dataFolder.isEmpty()) { QDir{dataFolder}.removeRecursively(); }
        }

        // Lets test.crashing crash the host in start().
        Run crash(bool required = false)
        {
            return run("keep", required, {{"AIDE_TEST_CRASH", "1"}});
        }

        // The handler answers @p decision.
        Run run(const QString& decision, bool required = false,
                const std::vector<std::pair<QString, QString>>& variables = {})
        {
            QProcessEnvironment environment =
                QProcessEnvironment::systemEnvironment();
            environment.remove("AIDE_TEST_CRASH");
            environment.remove("AIDE_DISABLE_PLUGINS");
            environment.insert("QT_QPA_PLATFORM", "offscreen");
            for (const auto& [variable, value] : variables) {
                environment.insert(variable, value);
            }

            QProcess process;
            process.setProcessEnvironment(environment);
            QStringList arguments{settings.path(), applicationName,
                                  location.path(), decision};
            if (required) { arguments << "required"; }
            process.start(AIDE_TEST_CRASH_HOST, arguments);
            REQUIRE(process.waitForFinished(timeoutInMs));

            // Without '\r': std::cout ends lines with "\r\n" on Windows. Not
            // trimmed: a line may end with a space.
            Run result{
                .exitCode = process.exitCode(),
                .lines    = QString::fromUtf8(process.readAllStandardOutput())
                             .remove('\r')
                             .split('\n', Qt::SkipEmptyParts)};
            const QString dataPrefix{"data "};
            for (const auto& line : result.lines) {
                if (line.startsWith(dataPrefix)) {
                    dataFolder = line.mid(dataPrefix.size());
                }
            }
            return result;
        }

        int argc{1};
        QByteArray name{"aide_test"};
        std::array<char*, 2> argv{name.data(), nullptr};
        // QProcess needs one.
        QCoreApplication application{argc, argv.data()};
        QTemporaryDir settings;
        TemporaryInstallLocation location;
        QString applicationName{
            "aide_crash_test_" +
            QUuid::createUuid().toString(QUuid::WithoutBraces)};
        QString dataFolder;
    };
} // namespace

TEST_CASE_METHOD(CrashHostFixture,
                 "After a plugin crashed the application, the next start "
                 "names it and applies the decision",
                 "[Application][Plugins][CrashRecovery]")
{
    REQUIRE(crash().exitCode == crashExitCode);

    SECTION("Disable")
    {
        const auto second = run("disable");

        REQUIRE(second.exitCode == 0);
        REQUIRE(second.has("suspect test.crashing 2.0.0 1 optional"));
        REQUIRE(second.has("plugin test.crashing not-running disabled "));

        const auto third = run("keep");
        REQUIRE_FALSE(third.askedAboutSuspects());
        REQUIRE(third.has("plugin test.crashing not-running disabled "));
    }
    SECTION("Skip this time")
    {
        const auto second = run("skip");

        REQUIRE(second.has("suspect test.crashing 2.0.0 1 optional"));
        REQUIRE(
            second.has("plugin test.crashing not-running enabled "
                       "Skipped after a crash"));

        const auto third = run("disable");
        REQUIRE_FALSE(third.askedAboutSuspects());
        REQUIRE(third.has("plugin test.crashing running enabled "));
    }
    SECTION("Keep enabled")
    {
        const auto second = run("keep");

        REQUIRE(second.has("suspect test.crashing 2.0.0 1 optional"));
        REQUIRE(second.has("plugin test.crashing running enabled "));

        const auto third = run("disable");
        REQUIRE_FALSE(third.askedAboutSuspects());
        REQUIRE(third.has("plugin test.crashing running enabled "));
    }
}

TEST_CASE_METHOD(CrashHostFixture,
                 "A Required Plugin that crashed the application can only be "
                 "skipped",
                 "[Application][Plugins][CrashRecovery]")
{
    REQUIRE(crash(true).exitCode == crashExitCode);

    const auto second = run("disable", true);

    REQUIRE(second.has("suspect test.crashing 2.0.0 1 required"));
    REQUIRE(second.has("not running test.crashing: Skipped after a crash"));
    REQUIRE(
        second.has("plugin test.crashing not-running enabled "
                   "Skipped after a crash"));
}

TEST_CASE_METHOD(CrashHostFixture,
                 "AIDE_DISABLE_PLUGINS starts without plugins and forgets the "
                 "crash",
                 "[Application][Plugins][CrashRecovery]")
{
    REQUIRE(crash(true).exitCode == crashExitCode);

    const auto second = run("disable", true, {{"AIDE_DISABLE_PLUGINS", "1"}});

    REQUIRE(second.exitCode == 0);
    REQUIRE_FALSE(second.askedAboutSuspects());
    REQUIRE(second.has("not running test.crashing: Started without plugins"));

    const auto third = run("disable", true);
    REQUIRE_FALSE(third.askedAboutSuspects());
    REQUIRE(third.has("plugin test.crashing running enabled "));
}
