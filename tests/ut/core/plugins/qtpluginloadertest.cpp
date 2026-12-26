#include <memory>

#include <catch2/catch_test_macros.hpp>

#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QUrl>

#include "mocksettings.hpp"
#include "pluginevents.hpp"
#include "plugins/buildvalues.hpp"
#include "plugins/enabledchoices.hpp"
#include "plugins/plugindescriptorreader.hpp"
#include "plugins/pluginmanager.hpp"
#include "plugins/qtpluginloader.hpp"
#include "recordinglogger.hpp"
#include "temporaryinstalllocation.hpp"

using aide::PluginId;
using aide::PluginState;
using aide::core::EnabledChoices;
using aide::core::PluginManager;
using aide::core::QtPluginLoader;
using aide::core::readPluginDescriptor;
using aide::test::MockSettings;
using aide::test::RecordingLogger;
using aide::test::takePluginEvents;
using aide::test::TemporaryInstallLocation;

TEST_CASE("The plugin loader reads the descriptor of a real library",
          "[Plugins]")
{
    TemporaryInstallLocation location;
    // The folder name is only a convention.
    const auto folder = location.install("test.minimal", "any folder");

    const auto libraries =
        QtPluginLoader{}.findLibraries(location.path()).plugins;

    REQUIRE(libraries.size() == 1);
    REQUIRE(QFileInfo{libraries.front().path}.path() == folder);
    const auto result =
        readPluginDescriptor(libraries.front().metadata, QLocale{"de_DE"});
    REQUIRE(result.format == 1);
    REQUIRE(result.errors.empty());
    REQUIRE(result.warnings.isEmpty());
    REQUIRE(result.unknownFields.isEmpty());
    const auto& descriptor = result.descriptor;
    REQUIRE(descriptor.id() == PluginId{"test.minimal"});
    REQUIRE(descriptor.vendor() == "aIDE tests");
    REQUIRE(descriptor.description() == "Tut nichts");
    REQUIRE(descriptor.group() == "Tests");
    REQUIRE(descriptor.projectUrl() == QUrl{"https://example.com/minimal"});
    REQUIRE(descriptor.docsUrl() ==
            QUrl{"http://example.com/minimal/docs?page=1#top"});
    REQUIRE(descriptor.copyright() == "2026 aIDE; @PROJECT_NAME@");
    REQUIRE(descriptor.license() == "MIT");
}

TEST_CASE("A plugin library with an unusable descriptor is listed, not loaded",
          "[Plugins]")
{
    TemporaryInstallLocation location;
    location.install("test.invalid");
    takePluginEvents();
    QtPluginLoader loader;
    MockSettings settings;
    const auto logger = std::make_shared<RecordingLogger>();

    PluginManager manager{loader,
                          {location.path()},
                          {.displayName = "Test",
                           .sdk = {.applicationId = "org.aide.test-application",
                                   .pluginApiVersion = "1.2.3"},
                           .buildValues = aide::core::aideBuildValues()},
                          {},
                          EnabledChoices{settings},
                          logger};
    REQUIRE(manager.startPlugins().empty());

    const auto plugins = manager.plugins();
    REQUIRE(plugins.size() == 1);
    REQUIRE(plugins.front().state == PluginState::Invalid);
    REQUIRE(plugins.front().displayName() == "Invalid");
    REQUIRE(plugins.front().reason.contains("version"));
    REQUIRE(takePluginEvents().isEmpty());
}

TEST_CASE("The plugin loader looks exactly one folder level deep", "[Plugins]")
{
    TemporaryInstallLocation location;

    SECTION("not directly in the Install Location")
    {
        location.install("test.minimal", ".");

        const auto found = QtPluginLoader{}.findLibraries(location.path());

        REQUIRE(found.plugins.empty());
        REQUIRE(found.misplaced.size() == 1);
        REQUIRE(found.misplaced.front().startsWith(location.path() + "/"));
    }
    SECTION("not in a folder of a plugin's folder")
    {
        location.install("test.minimal", "test.minimal/nested");

        const auto found = QtPluginLoader{}.findLibraries(location.path());

        REQUIRE(found.plugins.empty());
        REQUIRE(found.misplaced.isEmpty());
    }
}

TEST_CASE("The plugin loader ignores files that are not aIDE plugins",
          "[Plugins]")
{
    TemporaryInstallLocation location;
    const auto folder = location.install("test.minimal");
    location.installLibrary(AIDE_TEST_OTHER_LIBRARY, "test.minimal", "helper");
    const auto other =
        location.installLibrary(AIDE_TEST_OTHER_LIBRARY, "other", "other");
    // A file that only has the name of a library.
    QFile fake{QFileInfo{other}.path() + "/fake." + QFileInfo{other}.suffix()};
    REQUIRE(fake.open(QIODevice::WriteOnly));
    fake.write("not a library");
    fake.close();

    const auto found = QtPluginLoader{}.findLibraries(location.path());

    REQUIRE(found.plugins.size() == 1);
    REQUIRE(QFileInfo{found.plugins.front().path}.path() == folder);
}

TEST_CASE("A missing Install Location has no plugins", "[Plugins]")
{
    const auto found = QtPluginLoader{}.findLibraries("/does/not/exist");

    REQUIRE(found.plugins.empty());
    REQUIRE(found.misplaced.isEmpty());
}

TEST_CASE("The plugin loader creates a new plugin object on each load",
          "[Plugins]")
{
    TemporaryInstallLocation location;
    location.install("test.minimal");
    QtPluginLoader loader;
    const auto path =
        loader.findLibraries(location.path()).plugins.front().path;

    const auto first  = loader.load(path);
    const auto second = loader.load(path);

    REQUIRE(first.plugin != nullptr);
    REQUIRE(second.plugin != nullptr);
    REQUIRE(first.plugin != second.plugin);
}

// Only ELF linkers build such a library.
#if defined(Q_OS_UNIX) && !defined(Q_OS_DARWIN)
TEST_CASE("A library with a missing symbol can't be loaded", "[Plugins]")
{
    TemporaryInstallLocation location;
    location.install("test.unresolved");
    QtPluginLoader loader;

    const auto result =
        loader.load(loader.findLibraries(location.path()).plugins.front().path);

    REQUIRE(result.plugin == nullptr);
    REQUIRE(result.error.contains("definedNowhere"));
}
#endif

TEST_CASE("A library that can't be loaded gives the system's reason",
          "[Plugins]")
{
    const auto result = QtPluginLoader{}.load("/does/not/exist");

    REQUIRE(result.plugin == nullptr);
    REQUIRE_FALSE(result.error.isEmpty());
}
