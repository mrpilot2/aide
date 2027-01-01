#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <QStringList>

#include "plugins/applicationlibraries.hpp"

using aide::core::applicationLibrariesIn;

TEST_CASE("Libraries that plugins share with the application are recognised",
          "[Plugins]")
{
    const QString name = GENERATE(
        // Linux
        "libQt6Core.so.6", "libQt6Widgets.so.6.9.2", "libAideCore.so",
        "libAideQt6Application_d.so", "libAideQt6CoreApplication.so",
        "libspdlog.so.1.17", "libfmtd.so.12.1.0",
        // Windows
        "Qt6Core.dll", "Qt6Networkd.dll", "AideGui.dll", "AideQt6Widgets_d.dll",
        "spdlogd.dll", "fmt.dll", "AidePluginTesting.dll",
        // macOS
        "QtCore.framework", "libQt6Core.6.dylib", "libAideUtils.dylib",
        "libspdlog.1.17.dylib", "libfmt.12.dylib");
    CAPTURE(name.toStdString());

    REQUIRE(applicationLibrariesIn({name}) == QStringList{name});
}

TEST_CASE("Other files are not taken for libraries of the application",
          "[Plugins]")
{
    const QString name =
        GENERATE("com.acme.fmt.so", "libfmtlog.so", "libacme.dll", "fmt.txt",
                 "Qt6Core.pdb", "QtAwesome.dll", "libAideTools.so",
                 "acme.framework", "fmt", "libmyfmt.so");
    CAPTURE(name.toStdString());

    REQUIRE(applicationLibrariesIn({name}).isEmpty());
}
