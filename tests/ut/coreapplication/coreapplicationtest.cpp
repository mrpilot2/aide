#include <array>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <QCoreApplication>
#include <QStandardPaths>
#include <QString>
#include <QUuid>

#include <aide/coreapplication.hpp>

#include "outputcaptureguards.hpp"
#include "standardpathstestguards.hpp"

using aide::CoreApplication;
using aide::test::captureStdout;
using aide::test::EnvVarGuard;
using aide::test::StandardPathsTestModeGuard;

namespace
{
    std::string fileContents(const QString& fileName)
    {
        const std::ifstream file(fileName.toStdString(), std::ios::in);
        std::stringstream content;
        content << file.rdbuf();
        return content.str();
    }

    std::string uniqueLoggerName()
    {
        return "core_application_test_" +
               QUuid::createUuid().toString(QUuid::WithoutBraces).toStdString();
    }

    // A program's argc and argv, which QCoreApplication keeps references to.
    struct Arguments
    {
        int argc{1};
        std::string programName{"ut.aide.coreapplication"};
        std::array<char*, 2> argv{programName.data(), nullptr};
    };

    // The organization name is process-wide; each test sets its own.
    class OrganizationNameGuard
    {
    public:
        explicit OrganizationNameGuard(const QString& name)
            : m_previous{QCoreApplication::organizationName()}
        {
            QCoreApplication::setOrganizationName(name);
        }

        OrganizationNameGuard(const OrganizationNameGuard&)            = delete;
        OrganizationNameGuard& operator=(const OrganizationNameGuard&) = delete;
        OrganizationNameGuard(OrganizationNameGuard&&)                 = delete;
        OrganizationNameGuard& operator=(OrganizationNameGuard&&)      = delete;

        ~OrganizationNameGuard()
        {
            QCoreApplication::setOrganizationName(m_previous);
        }

    private:
        QString m_previous;
    };

    // Logs a probe through a new logger inside a stdout capture and returns
    // what reached stdout. The logger is created inside the capture: on
    // Windows the console sink picks up the stdout handle when it is created.
    std::string consoleOutputOfProbe(const std::string& probe)
    {
        const auto output = captureStdout([&probe] {
            auto logger = CoreApplication::logger(uniqueLoggerName());
            logger->critical("{}", probe);
            logger->flush();
        });
        REQUIRE(output.has_value());
        return output.value_or("");
    }
} // namespace

TEST_CASE("CoreApplication constructs without a display", "[CoreApplication]")
{
    const StandardPathsTestModeGuard testModeGuard;
    const OrganizationNameGuard organizationGuard("aide_company");
    // A QGuiApplication aborts on a platform plugin that doesn't exist.
    const EnvVarGuard platformGuard("QT_QPA_PLATFORM",
                                    "no-such-platform-plugin");
    const EnvVarGuard displayGuard("DISPLAY", "");
    const EnvVarGuard waylandGuard("WAYLAND_DISPLAY", "");

    Arguments args;
    const CoreApplication app(args.argc, args.argv.data());

    REQUIRE(QCoreApplication::instance() == &app);
}

TEST_CASE("CoreApplication throws without an organization name",
          "[CoreApplication]")
{
    const StandardPathsTestModeGuard testModeGuard;
    const OrganizationNameGuard organizationGuard("");

    Arguments args;
    REQUIRE_THROWS_AS(CoreApplication(args.argc, args.argv.data()),
                      std::runtime_error);
    REQUIRE(QCoreApplication::instance() == nullptr);
}

TEST_CASE("CoreApplication throws without an application name",
          "[CoreApplication]")
{
    const StandardPathsTestModeGuard testModeGuard;
    const OrganizationNameGuard organizationGuard("aide_company");
    QCoreApplication::setApplicationName("");

    Arguments args;
    REQUIRE_THROWS_AS(CoreApplication(args.argc, args.argv.data()),
                      std::runtime_error);
    REQUIRE(QCoreApplication::instance() == nullptr);
}

TEST_CASE("CoreApplication::logger writes to the application's log file",
          "[CoreApplication]")
{
    const StandardPathsTestModeGuard testModeGuard;
    const OrganizationNameGuard organizationGuard("aide_company");

    Arguments args;
    const CoreApplication app(args.argc, args.argv.data());

    auto logger = CoreApplication::logger();
    logger->info("core application log file probe");
    logger->flush();

    const QString expectedLogFile =
        QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + "/" +
        QCoreApplication::applicationName() + ".log";
    REQUIRE_THAT(
        fileContents(expectedLogFile),
        Catch::Matchers::ContainsSubstring("core application log file probe"));
}

TEST_CASE("CoreApplication doesn't log to the console by default",
          "[CoreApplication]")
{
    const StandardPathsTestModeGuard testModeGuard;
    const OrganizationNameGuard organizationGuard("aide_company");

    Arguments args;
    const CoreApplication app(args.argc, args.argv.data());

    REQUIRE_THAT(consoleOutputOfProbe("silent console probe"),
                 !Catch::Matchers::ContainsSubstring("silent console probe"));
}

#ifndef NDEBUG
TEST_CASE(
    "CoreApplication logs to the console after enableLoggingToConsole in debug "
    "builds",
    "[CoreApplication]")
{
    const StandardPathsTestModeGuard testModeGuard;
    const OrganizationNameGuard organizationGuard("aide_company");

    Arguments args;
    const CoreApplication app(args.argc, args.argv.data());
    CoreApplication::enableLoggingToConsole();

    const auto output = consoleOutputOfProbe("verbose console probe");
    CoreApplication::disableLoggingToConsole();

    REQUIRE_THAT(output,
                 Catch::Matchers::ContainsSubstring("verbose console probe"));
}
#endif

#ifdef __linux__
TEST_CASE("CoreApplication loads neither Qt Gui nor Qt Widgets",
          "[CoreApplication]")
{
    const std::ifstream maps("/proc/self/maps", std::ios::in);
    std::stringstream content;
    content << maps.rdbuf();

    REQUIRE_FALSE(content.str().empty());
    CHECK_THAT(content.str(), !Catch::Matchers::ContainsSubstring("libQt6Gui"));
    CHECK_THAT(content.str(),
               !Catch::Matchers::ContainsSubstring("libQt6Widgets"));
}
#endif
