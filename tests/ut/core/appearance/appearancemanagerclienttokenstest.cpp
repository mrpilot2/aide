#include <memory>

#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QColor>
#include <QSignalSpy>
#include <QString>
#include <QStyleHints>

#include <aide/appearancemanager.hpp>
#include <aide/colorscheme.hpp>
#include <aide/theme.hpp>

#include "mocksettings.hpp"
#include "recordinglogger.hpp"

using aide::AppearanceManager;
using aide::ColorScheme;
using aide::test::MockSettings;
using aide::test::RecordingLogger;

namespace
{
    void applyTheme(AppearanceManager& manager, const QString& themeName)
    {
        manager.applyAppearance(themeName, QApplication::font().family(),
                                QApplication::font().pointSize());
    }
} // namespace

TEST_CASE(
    "AppearanceManager color returns a Client Token's value for the "
    "active Color Scheme",
    "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    manager.defineToken("dps-bar", QColor("#112233"), QColor("#aabbcc"));

    applyTheme(manager, "Light");
    REQUIRE(manager.color("dps-bar") == QColor("#112233"));

    applyTheme(manager, "Dark");
    REQUIRE(manager.color("dps-bar") == QColor("#aabbcc"));
}

TEST_CASE(
    "AppearanceManager System Theme resolves a Client Token by the OS "
    "preference",
    "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    manager.defineToken("dps-bar", QColor("#112233"), QColor("#aabbcc"));
    applyTheme(manager, "System");

    const auto expected =
        (QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark)
            ? QColor("#aabbcc")
            : QColor("#112233");
    REQUIRE(manager.color("dps-bar") == expected);
}

TEST_CASE("AppearanceManager color returns a Theme's Client Token override",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    manager.defineToken("dps-bar", QColor("#112233"), QColor("#aabbcc"));
    manager.registerTheme({.name            = "Tuned",
                           .colorScheme     = ColorScheme::Dark,
                           .colors          = {},
                           .clientColors    = {{"dps-bar", QColor("#ff0000")}},
                           .iconThemeName   = "",
                           .iconSearchPaths = {}});

    applyTheme(manager, "Tuned");
    REQUIRE(manager.color("dps-bar") == QColor("#ff0000"));

    applyTheme(manager, "Dark");
    REQUIRE(manager.color("dps-bar") == QColor("#aabbcc"));
}

TEST_CASE("AppearanceManager defineToken at runtime emits appearanceChanged",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    applyTheme(manager, "Dark");
    const QSignalSpy spy(&manager, &aide::AppearanceManager::appearanceChanged);

    manager.defineToken("dps-bar", QColor("#112233"), QColor("#aabbcc"));

    REQUIRE(spy.count() == 1);
    REQUIRE(manager.color("dps-bar") == QColor("#aabbcc"));
}

TEST_CASE("AppearanceManager ignores a Client Token named like an aIDE token",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    applyTheme(manager, "Light");

    manager.defineToken("accent", QColor("#112233"), QColor("#aabbcc"));
    manager.defineToken("radius-control", QColor("#112233"), QColor("#aabbcc"));

    REQUIRE(manager.color("accent") == QColor("#2a62a6"));
    REQUIRE_FALSE(manager.color("radius-control").isValid());
}

TEST_CASE("AppearanceManager keeps the first definition of a Client Token",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    applyTheme(manager, "Light");

    manager.defineToken("dps-bar", QColor("#112233"), QColor("#aabbcc"));
    manager.defineToken("dps-bar", QColor("#445566"), QColor("#ddeeff"));

    REQUIRE(manager.color("dps-bar") == QColor("#112233"));
}

TEST_CASE("AppearanceManager warns about a colliding Client Token name",
          "[AppearanceManager]")
{
    auto logger = std::make_shared<RecordingLogger>();
    AppearanceManager manager{std::make_shared<MockSettings>(), logger};

    manager.defineToken("accent", QColor("#112233"), QColor("#aabbcc"));
    REQUIRE(logger->hasWarningMentioning("accent"));

    manager.defineToken("dps-bar", QColor("#112233"), QColor("#aabbcc"));
    REQUIRE_FALSE(logger->hasWarningMentioning("dps-bar"));
    manager.defineToken("dps-bar", QColor("#445566"), QColor("#ddeeff"));
    REQUIRE(logger->hasWarningMentioning("dps-bar"));
}
