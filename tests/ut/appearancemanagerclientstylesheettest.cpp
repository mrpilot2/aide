#include <memory>

#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QColor>
#include <QSignalSpy>
#include <QString>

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
    constexpr int ROUND_RADIUS = 10;

    void applyTheme(AppearanceManager& manager, const QString& themeName)
    {
        manager.applyAppearance(themeName, QApplication::font().family(),
                                QApplication::font().pointSize());
    }
} // namespace

TEST_CASE("AppearanceManager resolves a Theme's metric overrides in client QSS",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    manager.registerTheme({.name            = "Round",
                           .colorScheme     = ColorScheme::Light,
                           .colors          = {},
                           .metrics         = {.radiusControl = ROUND_RADIUS},
                           .iconThemeName   = "",
                           .iconSearchPaths = {}});
    manager.addStyleSheet(
        "QFrame#client { border-radius: ${radius-control}; }");

    applyTheme(manager, "Round");
    REQUIRE(
        qApp->styleSheet().contains("QFrame#client { border-radius: 10px; }"));

    applyTheme(manager, "Light");
    REQUIRE(
        qApp->styleSheet().contains("QFrame#client { border-radius: 4px; }"));
}

TEST_CASE("AppearanceManager appends client QSS after aIDE's style sheet",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    applyTheme(manager, "Light");
    const auto aideOnly = qApp->styleSheet();

    manager.addStyleSheet("QLabel#clientFirst { margin: 1px; }");
    manager.addStyleSheet("QLabel#clientSecond { margin: 2px; }");

    const auto sheet = qApp->styleSheet();
    REQUIRE(sheet.startsWith(aideOnly));
    const auto first  = sheet.indexOf("QLabel#clientFirst");
    const auto second = sheet.indexOf("QLabel#clientSecond");
    REQUIRE(first >= aideOnly.size());
    REQUIRE(second > first);
}

TEST_CASE(
    "AppearanceManager resolves aIDE and Client Tokens in client QSS for the "
    "active Theme",
    "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    manager.defineToken("dps-bar", QColor("#112233"), QColor("#aabbcc"));
    manager.addStyleSheet(
        "QLabel#client { color: ${accent}; background: ${dps-bar}; }");

    applyTheme(manager, "Light");
    REQUIRE(qApp->styleSheet().contains(
        "QLabel#client { color: #2a62a6; background: #112233; }"));

    applyTheme(manager, "Dark");
    const auto darkAccent = manager.color("accent").name(QColor::HexRgb);
    REQUIRE(darkAccent != "#2a62a6");
    REQUIRE(qApp->styleSheet().contains("QLabel#client { color: " + darkAccent +
                                        "; background: #aabbcc; }"));
}

TEST_CASE("AppearanceManager resolves metric tokens in client QSS",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    applyTheme(manager, "Light");

    manager.addStyleSheet(
        "QFrame#client { border-radius: ${radius-control}; }");

    REQUIRE(
        qApp->styleSheet().contains("QFrame#client { border-radius: 4px; }"));
}

TEST_CASE(
    "AppearanceManager warns about an unknown placeholder in client QSS and "
    "applies the rest",
    "[AppearanceManager]")
{
    auto logger = std::make_shared<RecordingLogger>();
    AppearanceManager manager{std::make_shared<MockSettings>(), logger};
    applyTheme(manager, "Light");

    manager.addStyleSheet(
        "QLabel#broken { color: ${no-such-token}; }\n"
        "QLabel#fine { color: ${accent}; }");

    REQUIRE(logger->hasWarningMentioning("no-such-token"));
    const auto sheet = qApp->styleSheet();
    REQUIRE(sheet.contains("QLabel#broken { color: ${no-such-token}; }"));
    REQUIRE(sheet.contains("QLabel#fine { color: #2a62a6; }"));
}

TEST_CASE("AppearanceManager addStyleSheet at runtime emits appearanceChanged",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    applyTheme(manager, "Light");
    const QSignalSpy spy(&manager, &aide::AppearanceManager::appearanceChanged);

    manager.addStyleSheet("QLabel#client { margin: 1px; }");

    REQUIRE(spy.count() == 1);
    REQUIRE(qApp->styleSheet().contains("QLabel#client { margin: 1px; }"));
}
