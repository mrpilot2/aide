#include <algorithm>
#include <cstddef>
#include <memory>
#include <string>

#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QColor>
#include <QSignalSpy>
#include <QString>

#include <aide/appearancemanager.hpp>
#include <aide/appearanceregistrations.hpp>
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
    constexpr auto STARTUP_THEME = "Client Dark";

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

    // A Client Token, a client style sheet using it and a Dark client Theme
    // overriding it, as a client registers them before the first apply.
    aide::AppearanceRegistrations clientAppearance(
        const QString& extraStyleSheet = {})
    {
        aide::AppearanceRegistrations registrations;
        registrations.clientTokens.push_back({.name  = "dps-bar",
                                              .light = QColor("#112233"),
                                              .dark  = QColor("#aabbcc")});
        registrations.styleSheets.append(
            "QLabel#client { background: ${dps-bar}; }" + extraStyleSheet);
        registrations.themes.push_back(
            {.name            = STARTUP_THEME,
             .colorScheme     = ColorScheme::Dark,
             .clientColors    = {{"dps-bar", QColor("#445566")}},
             .iconThemeName   = "",
             .iconSearchPaths = {}});
        return registrations;
    }

    void persistStartupTheme(const std::shared_ptr<MockSettings>& settings)
    {
        AppearanceManager writer{settings};
        writer.registerTheme(plainTheme(STARTUP_THEME));
        applyTheme(writer, STARTUP_THEME);
    }

    std::size_t warningsMentioning(const RecordingLogger& logger,
                                   const std::string& text)
    {
        return static_cast<std::size_t>(
            std::ranges::count_if(logger.lines(), [&text](const auto& line) {
                return line.level == aide::LogLevel::Warn &&
                       line.message.find(text) != std::string::npos;
            }));
    }
} // namespace

TEST_CASE("AppearanceManager startup registrations are in effect at once",
          "[AppearanceManager]")
{
    const AppearanceManager manager{std::make_shared<MockSettings>(), nullptr,
                                    clientAppearance()};

    // Nothing persisted: the System Theme, Light on the offscreen platform.
    REQUIRE(manager.activeThemeName() == "System");
    REQUIRE(manager.themeNames().contains(STARTUP_THEME));
    REQUIRE(manager.color("dps-bar") == QColor("#112233"));
    REQUIRE(
        qApp->styleSheet().contains("QLabel#client { background: #112233; }"));
}

TEST_CASE("AppearanceManager restores a persisted startup Theme",
          "[AppearanceManager]")
{
    auto settings = std::make_shared<MockSettings>();
    persistStartupTheme(settings);

    const AppearanceManager manager{settings, nullptr, clientAppearance()};

    REQUIRE(manager.activeThemeName() == STARTUP_THEME);
    REQUIRE(manager.colorScheme() == ColorScheme::Dark);
    REQUIRE(manager.color("dps-bar") == QColor("#445566"));
    REQUIRE(
        qApp->styleSheet().contains("QLabel#client { background: #445566; }"));
}

TEST_CASE("AppearanceManager applies the startup appearance once",
          "[AppearanceManager]")
{
    // Every apply warns once per unknown placeholder, so the warning count
    // is the number of applies.
    auto settings = std::make_shared<MockSettings>();
    persistStartupTheme(settings);
    auto logger = std::make_shared<RecordingLogger>();

    const AppearanceManager manager{
        settings, logger,
        clientAppearance("\nQLabel#probe { color: ${apply-probe}; }")};

    REQUIRE(manager.activeThemeName() == STARTUP_THEME);
    REQUIRE(warningsMentioning(*logger, "apply-probe") == 1);
}

TEST_CASE("AppearanceManager warns about an invalid startup registration",
          "[AppearanceManager]")
{
    auto logger        = std::make_shared<RecordingLogger>();
    auto registrations = clientAppearance();
    registrations.clientTokens.push_back({.name  = "accent",
                                          .light = QColor("#000000"),
                                          .dark  = QColor("#000000")});
    registrations.themes.push_back(plainTheme("Dark"));

    const AppearanceManager manager{std::make_shared<MockSettings>(), logger,
                                    registrations};

    REQUIRE(warningsMentioning(*logger, "accent") == 1);
    REQUIRE(warningsMentioning(*logger, "Dark") == 1);
    REQUIRE(manager.themeNames().count("Dark") == 1);
    REQUIRE(manager.color("accent") == QColor("#2a62a6"));
}

TEST_CASE("AppearanceManager runtime registrations after startup still apply",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>(), nullptr,
                              clientAppearance()};
    const QSignalSpy spy(&manager, &aide::AppearanceManager::appearanceChanged);

    manager.addStyleSheet("QLabel#late { margin: 1px; }");

    REQUIRE(spy.count() == 1);
    REQUIRE(qApp->styleSheet().contains("QLabel#late { margin: 1px; }"));
    REQUIRE(
        qApp->styleSheet().contains("QLabel#client { background: #112233; }"));
}
