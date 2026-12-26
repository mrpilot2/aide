#include <catch2/catch_test_macros.hpp>

#include <QDir>
#include <QStringList>
#include <QTemporaryDir>

#include "plugins/installlocations.hpp"
#include "recordinglogger.hpp"

using aide::core::findInstallLocations;
using aide::test::RecordingLogger;

namespace
{
    // An application's folder with the folders "one", "two" and "three".
    struct InstallLocationsFixture
    {
        InstallLocationsFixture()
        {
            REQUIRE(folder.isValid());
            for (const auto* name : {"one", "two", "three"}) {
                REQUIRE(QDir{folder.path()}.mkdir(name));
            }
        }

        [[nodiscard]] QString path(const QString& name) const
        {
            return QDir::cleanPath(folder.filePath(name));
        }

        [[nodiscard]] QStringList find(const QStringList& client,
                                       const QString& environment = {}) const
        {
            return findInstallLocations({.environment       = environment,
                                         .client            = client,
                                         .applicationFolder = folder.path()},
                                        logger);
        }

        QTemporaryDir folder;
        RecordingLogger logger;
    };
} // namespace

TEST_CASE_METHOD(InstallLocationsFixture,
                 "Install Locations are absolute or in the application's "
                 "folder",
                 "[Plugins]")
{
    REQUIRE(find({path("two"), "one", "two/../three"}) ==
            QStringList{path("two"), path("one"), path("three")});
}

TEST_CASE_METHOD(InstallLocationsFixture,
                 "Install Locations that don't exist are skipped", "[Plugins]")
{
    REQUIRE(find({"missing", "one"}) == QStringList{path("one")});
    REQUIRE(logger.hasDebugMentioning("missing"));
    REQUIRE_FALSE(logger.hasWarning());
}

TEST_CASE_METHOD(InstallLocationsFixture,
                 "Install Locations from the environment come first and are "
                 "logged",
                 "[Plugins]")
{
    const QString environment = path("two") + QDir::listSeparator() +
                                path("missing") + QDir::listSeparator() +
                                path("three") + QDir::listSeparator();

    REQUIRE(find({"one"}, environment) ==
            QStringList{path("two"), path("three"), path("one")});
    for (const auto* name : {"two", "missing", "three"}) {
        REQUIRE(logger.hasInfoMentioning(path(name).toStdString()));
    }
    REQUIRE_FALSE(logger.hasInfoMentioning(path("one").toStdString()));
}

TEST_CASE_METHOD(InstallLocationsFixture,
                 "An Install Location named twice is searched once",
                 "[Plugins]")
{
    REQUIRE(find({"one", "two"}, path("two")) ==
            QStringList{path("two"), path("one")});
}

TEST_CASE("Install Locations that can't be resolved are ignored with a warning",
          "[Plugins]")
{
    const RecordingLogger logger;

    SECTION("an empty one")
    {
        REQUIRE(findInstallLocations({.environment       = {},
                                      .client            = {""},
                                      .applicationFolder = QDir::tempPath()},
                                     logger)
                    .isEmpty());
    }
    SECTION("a relative one without an application's folder")
    {
        REQUIRE(
            findInstallLocations(
                {.environment = {}, .client = {"."}, .applicationFolder = {}},
                logger)
                .isEmpty());
    }

    REQUIRE(logger.hasWarning());
}
