#include <array>
#include <memory>

#include <catch2/catch_test_macros.hpp>

#include <QByteArray>
#include <QDir>
#include <QList>
#include <QTimer>

#include <aide/application.hpp>
#include <aide/applicationconfig.hpp>
#include <aide/notificationmanagerinterface.hpp>

#include "pluginevents.hpp"
#include "storedsettingsguard.hpp"
#include "temporaryinstalllocation.hpp"

using aide::Application;
using aide::ApplicationConfig;
using aide::test::StoredSettingsGuard;
using aide::test::takePluginEvents;
using aide::test::TemporaryInstallLocation;

using Events = QList<QByteArray>;

namespace
{
    struct PluginsFixture
    {
        PluginsFixture()
        {
            Application::disableLoggingToConsole();
            Application::setApplicationName("aide_test");
            Application::setOrganizationName("aide_company");
            takePluginEvents();
        }

        [[nodiscard]] std::unique_ptr<Application> createApplication(
            const ApplicationConfig& config)
        {
            return std::make_unique<Application>(argc, argv.data(), config);
        }

        static ApplicationConfig configFor(const QString& installLocation)
        {
            return ApplicationConfig{}
                .setEnabled(ApplicationConfig::Feature::Plugins, true)
                .addPluginLocation(installLocation);
        }

        TemporaryInstallLocation location;
        int argc{1};
        QByteArray name{"aide_test"};
        std::array<char*, 2> argv{name.data(), nullptr};
    };
} // namespace

TEST_CASE_METHOD(
    PluginsFixture,
    "A plugin runs from startPlugins() until the application quits",
    "[Application][Plugins]")
{
    location.install("test.minimal");
    const auto app = createApplication(configFor(location.path()));
    REQUIRE(takePluginEvents().isEmpty());

    app->startPlugins();
    REQUIRE(takePluginEvents() == Events{"start Minimal"});

    // Not quit(), which shows the exit confirmation.
    QTimer::singleShot(0, app.get(), [] { QCoreApplication::exit(); });
    REQUIRE(Application::exec() == 0);
    REQUIRE(takePluginEvents() == Events{"stop Minimal"});
}

TEST_CASE_METHOD(PluginsFixture,
                 "Destroying an application that never ran stops its plugins",
                 "[Application][Plugins]")
{
    location.install("test.minimal");
    auto app = createApplication(configFor(location.path()));
    app->startPlugins();

    app.reset();

    REQUIRE(takePluginEvents() == Events{"start Minimal", "stop Minimal"});
}

TEST_CASE_METHOD(PluginsFixture, "A failing plugin doesn't affect the others",
                 "[Application][Plugins]")
{
    location.install("test.failing");
    location.install("test.minimal");
    auto app = createApplication(configFor(location.path()));

    app->startPlugins();
    app.reset();

    REQUIRE(takePluginEvents() ==
            Events{"start Failing", "start Minimal", "stop Minimal"});
}

TEST_CASE_METHOD(PluginsFixture,
                 "A plugin built for something else is reported, not run",
                 "[Application][Plugins]")
{
    const StoredSettingsGuard settings;
    location.install("test.incompatible");
    location.install("test.minimal");

    auto app = createApplication(configFor(location.path()));
    app->startPlugins();

    REQUIRE(takePluginEvents() == Events{"start Minimal"});
    const auto posted = app->notificationManager().notifications();
    REQUIRE(posted.size() == 1);
    REQUIRE(posted.front().content.contains("Incompatible: "));
    REQUIRE(posted.front().content.contains("6.0.0"));

    // Said once, so not again at the next start.
    app.reset();
    app = createApplication(configFor(location.path()));
    app->startPlugins();
    REQUIRE(app->notificationManager().notifications().empty());
}

TEST_CASE_METHOD(PluginsFixture,
                 "A relative Install Location is in the application's folder",
                 "[Application][Plugins]")
{
    location.install("test.minimal");
    // applicationDirPath() needs an application object.
    auto app = createApplication({});
    const auto relative =
        QDir{Application::applicationDirPath()}.relativeFilePath(
            location.path());
    if (QDir::isAbsolutePath(relative)) {
        SKIP("The temporary folder is on another drive");
    }

    app.reset();
    app = createApplication(configFor(relative));
    app->startPlugins();

    REQUIRE(takePluginEvents() == Events{"start Minimal"});
}

TEST_CASE_METHOD(PluginsFixture, "Without the Plugins feature no plugin runs",
                 "[Application][Plugins]")
{
    location.install("test.minimal");
    const auto app = createApplication(
        configFor(location.path())
            .setEnabled(ApplicationConfig::Feature::Plugins, false));

    app->startPlugins();

    REQUIRE(takePluginEvents().isEmpty());
}
