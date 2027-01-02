#include <memory>

#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QStringList>
#include <QUrl>

#include <aide/appearancemanager.hpp>
#include <aide/notificationmanager.hpp>
#include <aide/settings/settingspageregistry.hpp>

#ifdef Q_OS_WIN
#include <algorithm>
#include <array>
#include <cstddef>
#include <filesystem>
#include <vector>

#include <system_error>

// clang-format off: psapi.h needs the types of windows.h.
#include <qt_windows.h>
#include <psapi.h>
// clang-format on
#endif

#include "mainwindow/closecheckregistry.hpp"
#include "mocksettings.hpp"
#include "pluginevents.hpp"
#include "plugins/buildvalues.hpp"
#include "plugins/enabledchoices.hpp"
#include "plugins/plugindescriptorreader.hpp"
#include "plugins/pluginmanager.hpp"
#include "plugins/qtpluginloader.hpp"
#include "plugins/serviceregistry.hpp"
#include "recordinglogger.hpp"
#include "temporaryinstalllocation.hpp"
#include "toolwindowsession.hpp"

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
using aide::test::ToolWindowSession;

#ifdef Q_OS_WIN
namespace
{
    // How many modules of this process come from the file @p path.
    std::ptrdiff_t loadedModules(const QString& path)
    {
        constexpr std::size_t maximum{4096};
        std::vector<HMODULE> modules(maximum);
        DWORD size{};
        REQUIRE(EnumProcessModules(
            GetCurrentProcess(), modules.data(),
            static_cast<DWORD>(modules.size() * sizeof(HMODULE)), &size));
        modules.resize(std::min(maximum, size / sizeof(HMODULE)));

        // Not by comparing paths: a second module of the same file may have
        // been loaded under another spelling.
        const std::filesystem::path expected{path.toStdWString()};
        return std::ranges::count_if(modules, [&](HMODULE handle) {
            std::array<wchar_t, MAX_PATH> file{};
            GetModuleFileNameW(handle, file.data(), MAX_PATH);
            std::error_code error;
            return std::filesystem::equivalent(expected, file.data(), error);
        });
    }
} // namespace
#endif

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
    REQUIRE(descriptor.helpBaseUrl() ==
            QUrl{"https://example.com/minimal/help"});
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
    ToolWindowSession session;
    // The Plugin Contexts reach the appearance, which needs an application.
    int argc{1};
    QByteArray name{"aide_test"};
    std::array<char*, 2> argv{name.data(), nullptr};
    const QApplication app{argc, argv.data()};
    aide::core::SettingsPageRegistry settingsPages;
    aide::NotificationManager notifications{settings};
    aide::AppearanceManager appearance{std::make_shared<MockSettings>()};
    const auto logger = std::make_shared<RecordingLogger>();
    aide::core::CloseCheckRegistry closeChecks{logger};
    aide::core::ServiceRegistry services{logger};

    PluginManager manager{loader,
                          {location.path()},
                          {.displayName = "Test",
                           .sdk = {.applicationId = "org.aide.test-application",
                                   .pluginApiVersion = "1.2.3"},
                           .buildValues = aide::core::aideBuildValues()},
                          {},
                          EnabledChoices{settings},
                          {.actionRegistry        = *session.registry,
                           .toolWindowManager     = session.manager,
                           .versionableSettings   = settings,
                           .unversionableSettings = settings,
                           .dialogParent          = nullptr,
                           .settingsPageRegistry  = settingsPages,
                           .notificationManager   = notifications,
                           .createBanners         = {},
                           .mainWindow            = nullptr,
                           .appearanceManager     = appearance,
                           .closeCheckRegistry    = closeChecks,
                           .serviceRegistry       = services,
                           .help                  = session.help,
                           .createLogger          = {},
                           .installTranslations   = {},
                           .removeTranslations    = {}},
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

TEST_CASE("The plugin loader names what else is in a plugin's folder",
          "[Plugins]")
{
    TemporaryInstallLocation location;
    const auto folder = location.install("test.minimal");
    const auto helper = location.installLibrary(AIDE_TEST_OTHER_LIBRARY,
                                                "test.minimal", "helper");
    REQUIRE(QDir{folder}.mkdir("QtCore.framework"));

    const auto found = QtPluginLoader{}.findLibraries(location.path());

    REQUIRE(found.plugins.size() == 1);
    // Some linkers put further files next to the plugin, such as a PDB.
    const auto& [path, metadata, neighbours] = found.plugins.front();
    REQUIRE(neighbours.contains("QtCore.framework"));
    REQUIRE(neighbours.contains(QFileInfo{helper}.fileName()));
    REQUIRE_FALSE(neighbours.contains(QFileInfo{path}.fileName()));
}

TEST_CASE("The plugin loader reads the descriptor of a loaded library",
          "[Plugins]")
{
    TemporaryInstallLocation location;
    location.install("test.minimal");
    QtPluginLoader loader;
    const auto before = loader.findLibraries(location.path()).plugins.front();
    REQUIRE(loader.load(before.path).plugin != nullptr);

    const auto after = QtPluginLoader{}.findLibraries(location.path());

    REQUIRE(after.plugins.size() == 1);
    REQUIRE(after.plugins.front().metadata == before.metadata);
}

#ifdef Q_OS_WIN
// The loader loads a library itself before Qt does. Were Qt not to get the same
// module, the plugin would be in the process twice.
TEST_CASE("The plugin loader loads a library once, however its path is spelled",
          "[Plugins]")
{
    TemporaryInstallLocation location;
    location.install("test.minimal");
    QtPluginLoader loader;
    const auto path =
        loader.findLibraries(location.path()).plugins.front().path;
    std::array<wchar_t, MAX_PATH> shortPath{};
    REQUIRE(
        GetShortPathNameW(QDir::toNativeSeparators(path).toStdWString().c_str(),
                          shortPath.data(), MAX_PATH) != 0);

    for (const auto& spelling :
         {path, QDir::toNativeSeparators(path), path.toUpper(), path.toLower(),
          QString::fromWCharArray(shortPath.data())}) {
        CAPTURE(spelling.toStdString());
        REQUIRE(loader.load(spelling).plugin != nullptr);
        REQUIRE(loadedModules(path) == 1);
    }
}
#endif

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
