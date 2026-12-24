#include <catch2/catch_test_macros.hpp>

#include <QDir>
#include <QFile>
#include <QFileInfo>

#include "plugins/plugindescriptorreader.hpp"
#include "plugins/qtpluginloader.hpp"
#include "temporaryinstalllocation.hpp"

using aide::PluginDescriptor;
using aide::PluginId;
using aide::core::QtPluginLoader;
using aide::core::readPluginDescriptor;
using aide::test::TemporaryInstallLocation;

TEST_CASE("The plugin loader reads the descriptor of a real library",
          "[Plugins]")
{
    TemporaryInstallLocation location;
    // The folder name is only a convention.
    const auto folder = location.install("test.minimal", "any folder");

    const auto libraries = QtPluginLoader{}.findLibraries(location.path());

    REQUIRE(libraries.size() == 1);
    REQUIRE(QFileInfo{libraries.front().path}.path() == folder);
    const auto descriptor =
        readPluginDescriptor(libraries.front().metadata)
            .descriptor.value_or(PluginDescriptor{{}, {}, {}, {}});
    REQUIRE(descriptor.id() == PluginId{"test.minimal"});
    REQUIRE(descriptor.vendor() == "aIDE tests");
}

TEST_CASE("The plugin loader looks exactly one folder level deep", "[Plugins]")
{
    TemporaryInstallLocation location;

    SECTION("not directly in the Install Location")
    {
        location.install("test.minimal", ".");
    }
    SECTION("not in a folder of a plugin's folder")
    {
        location.install("test.minimal", "test.minimal/nested");
    }

    REQUIRE(QtPluginLoader{}.findLibraries(location.path()).empty());
}

TEST_CASE("The plugin loader ignores files that are not aIDE plugins",
          "[Plugins]")
{
    TemporaryInstallLocation location;
    const auto folder = location.install("test.minimal");
    const auto plugin = QFileInfo{
        QDir{folder}.entryInfoList(QDir::Files).constFirst().filePath()};

    QFile other{folder + "/other." + plugin.suffix()};
    REQUIRE(other.open(QIODevice::WriteOnly));
    other.write("not a library");
    other.close();
    REQUIRE(QFile::copy(AIDE_TEST_OTHER_LIBRARY,
                        folder + "/helper." + plugin.suffix()));

    REQUIRE(QtPluginLoader{}.findLibraries(location.path()).size() == 1);
}

TEST_CASE("A missing Install Location has no plugins", "[Plugins]")
{
    REQUIRE(QtPluginLoader{}.findLibraries("/does/not/exist").empty());
}

TEST_CASE("The plugin loader creates a new plugin object on each load",
          "[Plugins]")
{
    TemporaryInstallLocation location;
    location.install("test.minimal");
    QtPluginLoader loader;
    const auto path = loader.findLibraries(location.path()).front().path;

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
        loader.load(loader.findLibraries(location.path()).front().path);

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
