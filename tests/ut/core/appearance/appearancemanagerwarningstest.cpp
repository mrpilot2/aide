#include <memory>

#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QColor>
#include <QIcon>
#include <QSignalSpy>
#include <QString>

#include <aide/appearancemanager.hpp>
#include <aide/colorscheme.hpp>
#include <aide/theme.hpp>

#include "mocksettings.hpp"
#include "recordinglogger.hpp"

using aide::AppearanceManager;
using aide::ColorScheme;
using aide::Theme;
using aide::test::MockSettings;
using aide::test::RecordingLogger;

namespace
{
    Theme plainTheme(const QString& name)
    {
        return {.name            = name,
                .colorScheme     = ColorScheme::Light,
                .iconThemeName   = "",
                .iconSearchPaths = {}};
    }

    void applyTheme(AppearanceManager& manager, const QString& themeName)
    {
        manager.applyAppearance(themeName, QApplication::font().family(),
                                QApplication::font().pointSize());
    }
} // namespace

TEST_CASE("AppearanceManager duplicate registerTheme logs a warning",
          "[AppearanceManager]")
{
    auto logger = std::make_shared<RecordingLogger>();
    AppearanceManager manager{std::make_shared<MockSettings>(), logger};
    manager.registerTheme(plainTheme("CustomTheme"));

    REQUIRE_NOTHROW(manager.registerTheme(plainTheme("CustomTheme")));

    REQUIRE(logger->hasWarningMentioning("CustomTheme"));
    REQUIRE(manager.themeNames().count("CustomTheme") == 1);
}

TEST_CASE("AppearanceManager duplicate registerTheme keeps the first Theme",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>(),
                              std::make_shared<RecordingLogger>()};
    auto first           = plainTheme("CustomTheme");
    first.colors.accent  = QColor("#ff8800");
    auto second          = plainTheme("CustomTheme");
    second.colors.accent = QColor("#00ff00");
    manager.registerTheme(first);
    manager.registerTheme(second);

    applyTheme(manager, "CustomTheme");

    REQUIRE(manager.color("accent") == QColor("#ff8800"));
}

TEST_CASE(
    "AppearanceManager registerTheme with a built-in name logs a "
    "warning and keeps the built-in",
    "[AppearanceManager]")
{
    auto logger = std::make_shared<RecordingLogger>();
    AppearanceManager manager{std::make_shared<MockSettings>(), logger};
    auto impostor        = plainTheme("Dark");
    impostor.colorScheme = ColorScheme::Light;

    REQUIRE_NOTHROW(manager.registerTheme(impostor));
    applyTheme(manager, "Dark");

    REQUIRE(logger->hasWarningMentioning("Dark"));
    REQUIRE(manager.themeNames().size() == 3);
    REQUIRE(manager.colorScheme() == ColorScheme::Dark);
}

TEST_CASE(
    "AppearanceManager applyAppearance with an unknown Theme logs a "
    "warning and keeps the active Theme",
    "[AppearanceManager]")
{
    auto logger = std::make_shared<RecordingLogger>();
    AppearanceManager manager{std::make_shared<MockSettings>(), logger};
    applyTheme(manager, "Dark");
    const QSignalSpy spy(&manager, &aide::AppearanceManager::appearanceChanged);

    REQUIRE_NOTHROW(applyTheme(manager, "No Such Theme"));

    REQUIRE(logger->hasWarningMentioning("No Such Theme"));
    REQUIRE(manager.activeThemeName() == "Dark");
    REQUIRE(manager.colorScheme() == ColorScheme::Dark);
    REQUIRE(spy.count() == 0);
}

TEST_CASE(
    "AppearanceManager applyAppearance with an unknown Theme does not "
    "persist it",
    "[AppearanceManager]")
{
    auto settings = std::make_shared<MockSettings>();
    {
        AppearanceManager writer{settings, std::make_shared<RecordingLogger>()};
        applyTheme(writer, "Dark");
        applyTheme(writer, "No Such Theme");
    }
    const AppearanceManager reader{settings};

    REQUIRE(reader.activeThemeName() == "Dark");
}

TEST_CASE(
    "AppearanceManager addIconSearchPath for an unknown Theme logs a "
    "warning and has no effect",
    "[AppearanceManager]")
{
    auto logger = std::make_shared<RecordingLogger>();
    AppearanceManager manager{std::make_shared<MockSettings>(), logger};

    REQUIRE_NOTHROW(
        manager.addIconSearchPath("No Such Theme", ":/unknown/icon/path"));
    manager.registerTheme(plainTheme("No Such Theme"));
    applyTheme(manager, "No Such Theme");

    REQUIRE(logger->hasWarningMentioning("No Such Theme"));
    REQUIRE_FALSE(QIcon::themeSearchPaths().contains(":/unknown/icon/path"));
}

TEST_CASE("AppearanceManager color of an unknown token logs a warning",
          "[AppearanceManager]")
{
    auto logger = std::make_shared<RecordingLogger>();
    const AppearanceManager manager{std::make_shared<MockSettings>(), logger};

    REQUIRE_FALSE(manager.color("no-such-colour").isValid());
    REQUIRE(logger->hasWarningMentioning("no-such-colour"));
}

TEST_CASE("AppearanceManager metric of an unknown token logs a warning",
          "[AppearanceManager]")
{
    auto logger = std::make_shared<RecordingLogger>();
    const AppearanceManager manager{std::make_shared<MockSettings>(), logger};

    REQUIRE(manager.metric("no-such-metric") == 0);
    REQUIRE(logger->hasWarningMentioning("no-such-metric"));
}

TEST_CASE("AppearanceManager known lookups log no warning",
          "[AppearanceManager]")
{
    auto logger = std::make_shared<RecordingLogger>();
    AppearanceManager manager{std::make_shared<MockSettings>(), logger};
    applyTheme(manager, "Light");

    (void)manager.color("accent");
    (void)manager.metric("space-md");
    manager.addIconSearchPath("Light", ":/known/icon/path");

    REQUIRE_FALSE(logger->hasWarning());
}

TEST_CASE(
    "AppearanceManager tells whether a Theme or Client Token was "
    "registered",
    "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};

    REQUIRE(manager.registerTheme(plainTheme("Solarized")));
    REQUIRE(manager.defineToken("diff-added", QColor("#00ff00"),
                                QColor("#008800")));

    REQUIRE_FALSE(manager.registerTheme(plainTheme("Solarized")));
    REQUIRE_FALSE(manager.registerTheme(plainTheme("Dark")));
    REQUIRE_FALSE(manager.defineToken("diff-added", QColor("#ff0000"),
                                      QColor("#880000")));
    REQUIRE_FALSE(
        manager.defineToken("accent", QColor("#ff0000"), QColor("#880000")));
}
