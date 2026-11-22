#include <array>
#include <memory>

#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QFile>
#include <QIcon>
#include <QPalette>
#include <QSignalSpy>
#include <QStyleHints>

#include <aide/appearancemanager.hpp>
#include <aide/colorscheme.hpp>
#include <aide/notificationtype.hpp>
#include <aide/theme.hpp>
#include <aide/themetokens.hpp>

#include "mocksettings.hpp"

using aide::AppearanceManager;
using aide::ColorScheme;
using aide::NotificationType;
using aide::Theme;
using aide::ThemeColors;
using aide::test::MockSettings;

TEST_CASE("AppearanceManager has three built-in themes", "[AppearanceManager]")
{
    const AppearanceManager manager{std::make_shared<MockSettings>()};

    SECTION("total count is three")
    {
        REQUIRE(manager.themeNames().size() == 3);
    }

    SECTION("System theme is present")
    {
        REQUIRE(manager.themeNames().contains("System"));
    }

    SECTION("Light theme is present")
    {
        REQUIRE(manager.themeNames().contains("Light"));
    }

    SECTION("Dark theme is present")
    {
        REQUIRE(manager.themeNames().contains("Dark"));
    }

    SECTION("default active theme is System")
    {
        REQUIRE(manager.activeThemeName() == "System");
    }
}

TEST_CASE("AppearanceManager registerTheme", "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};

    SECTION("succeeds for a new unique theme name")
    {
        const Theme custom{.name            = "CustomTheme",
                           .colorScheme     = ColorScheme::Light,
                           .iconThemeName   = "",
                           .iconSearchPaths = {}};
        REQUIRE_NOTHROW(manager.registerTheme(custom));
        REQUIRE(manager.themeNames().contains("CustomTheme"));
    }

    SECTION("throws on duplicate consumer-defined name")
    {
        manager.registerTheme({.name            = "CustomTheme",
                               .colorScheme     = ColorScheme::Light,
                               .iconThemeName   = "",
                               .iconSearchPaths = {}});
        REQUIRE_THROWS_AS(
            manager.registerTheme({.name            = "CustomTheme",
                                   .colorScheme     = ColorScheme::Light,
                                   .iconThemeName   = "",
                                   .iconSearchPaths = {}}),
            std::invalid_argument);
    }

    SECTION("throws when name matches a built-in theme")
    {
        REQUIRE_THROWS_AS(
            manager.registerTheme({.name            = "Light",
                                   .colorScheme     = ColorScheme::Light,
                                   .iconThemeName   = "",
                                   .iconSearchPaths = {}}),
            std::invalid_argument);
    }
}

TEST_CASE("AppearanceManager colorScheme", "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};

    SECTION("Light theme returns Light")
    {
        manager.applyAppearance("Light", QApplication::font().family(),
                                QApplication::font().pointSize());
        REQUIRE(manager.colorScheme() == ColorScheme::Light);
    }

    SECTION("Dark theme returns Dark")
    {
        manager.applyAppearance("Dark", QApplication::font().family(),
                                QApplication::font().pointSize());
        REQUIRE(manager.colorScheme() == ColorScheme::Dark);
    }

    SECTION("System theme returns a valid color scheme")
    {
        manager.applyAppearance("System", QApplication::font().family(),
                                QApplication::font().pointSize());
        const auto scheme = manager.colorScheme();
        REQUIRE((scheme == ColorScheme::Light || scheme == ColorScheme::Dark));
    }
}

TEST_CASE("AppearanceManager colorSchemeChanged signal", "[AppearanceManager]")
{
    qRegisterMetaType<aide::ColorScheme>();

    AppearanceManager manager{std::make_shared<MockSettings>()};

    SECTION("is emitted when color scheme changes from Light to Dark")
    {
        manager.applyAppearance("Light", QApplication::font().family(),
                                QApplication::font().pointSize());

        const QSignalSpy spy(&manager,
                             SIGNAL(colorSchemeChanged(aide::ColorScheme)));

        manager.applyAppearance("Dark", QApplication::font().family(),
                                QApplication::font().pointSize());

        REQUIRE(spy.count() == 1);
    }

    SECTION("is not emitted when color scheme stays the same")
    {
        manager.applyAppearance("Light", QApplication::font().family(),
                                QApplication::font().pointSize());

        const QSignalSpy spy(&manager,
                             SIGNAL(colorSchemeChanged(aide::ColorScheme)));

        manager.applyAppearance("Light", QApplication::font().family(),
                                QApplication::font().pointSize());

        REQUIRE(spy.count() == 0);
    }
}

TEST_CASE("AppearanceManager appearanceChanged signal", "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};

    SECTION("is emitted on every applyAppearance call")
    {
        const QSignalSpy spy(&manager, SIGNAL(appearanceChanged()));

        manager.applyAppearance("Light", QApplication::font().family(),
                                QApplication::font().pointSize());
        manager.applyAppearance("Light", QApplication::font().family(),
                                QApplication::font().pointSize());

        REQUIRE(spy.count() == 2);
    }
}

TEST_CASE("AppearanceManager settings save and restore", "[AppearanceManager]")
{
    auto settings = std::make_shared<MockSettings>();

    SECTION("restores theme, font family, and font size from settings")
    {
        constexpr int testFontSize = 14;
        {
            AppearanceManager writer{settings};
            writer.applyAppearance("Dark", "Courier", testFontSize);
        }

        const AppearanceManager reader{settings};
        REQUIRE(reader.activeThemeName() == "Dark");
        REQUIRE(reader.activeFont().family() == "Courier");
        REQUIRE(reader.activeFont().pointSize() == testFontSize);
    }

    SECTION("defaults to System theme when no settings are saved")
    {
        const AppearanceManager manager{std::make_shared<MockSettings>()};
        REQUIRE(manager.activeThemeName() == "System");
    }

    SECTION("honors a persisted theme registered after construction")
    {
        constexpr int testFontSize = 14;
        {
            AppearanceManager writer{settings};
            writer.registerTheme({.name            = "Demo Blue",
                                  .colorScheme     = ColorScheme::Light,
                                  .iconThemeName   = "",
                                  .iconSearchPaths = {}});
            writer.applyAppearance("Demo Blue", "Courier", testFontSize);
        }

        // The consumer theme is not known at construction, so restore falls
        // back to the default System theme ...
        AppearanceManager reader{settings};
        REQUIRE(reader.activeThemeName() == "System");

        // ... but registering it later must apply the persisted choice.
        reader.registerTheme({.name            = "Demo Blue",
                              .colorScheme     = ColorScheme::Light,
                              .iconThemeName   = "",
                              .iconSearchPaths = {}});
        REQUIRE(reader.activeThemeName() == "Demo Blue");
        REQUIRE(reader.activeFont().family() == "Courier");
        REQUIRE(reader.activeFont().pointSize() == testFontSize);
    }

    SECTION("does not switch when a non-persisted theme is registered later")
    {
        constexpr int testFontSize = 14;
        {
            AppearanceManager writer{settings};
            writer.applyAppearance("Dark", "Courier", testFontSize);
        }

        AppearanceManager reader{settings};
        REQUIRE(reader.activeThemeName() == "Dark");

        reader.registerTheme({.name            = "Demo Blue",
                              .colorScheme     = ColorScheme::Light,
                              .iconThemeName   = "",
                              .iconSearchPaths = {}});
        REQUIRE(reader.activeThemeName() == "Dark");
    }
}

TEST_CASE("AppearanceManager addIconSearchPath for known theme",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};

    REQUIRE_NOTHROW(manager.addIconSearchPath("Light", ":/some/icon/path"));
}

TEST_CASE("AppearanceManager addIconSearchPath for unknown theme",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};

    REQUIRE_THROWS_AS(manager.addIconSearchPath("Unknown", ":/some/icon/path"),
                      std::invalid_argument);
}

TEST_CASE("AppearanceManager addIconSearchPath accumulates paths",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    manager.addIconSearchPath("Light", ":/path/one");
    manager.addIconSearchPath("Light", ":/path/two");

    manager.applyAppearance("Light", QApplication::font().family(),
                            QApplication::font().pointSize());

    const auto paths = QIcon::themeSearchPaths();
    REQUIRE(paths.contains(":/path/one"));
    REQUIRE(paths.contains(":/path/two"));
}

TEST_CASE("Bundled aide icon theme resources are registered at runtime",
          "[AppearanceManager]")
{
    // Guards the regression where icon_themes.qrc was never initialized in the
    // static-library build, leaving :/aide/icons absent so the aide-dark /
    // aide-light themes activated by AppearanceManager resolved no icons.
    // Deliberately checks resource presence rather than rendering an icon:
    // loading an SVG through the icon engine and tearing down a per-test
    // QApplication crashes under AddressSanitizer.
    REQUIRE(QFile::exists(":/aide/icons/aide-dark/index.theme"));
    REQUIRE(QFile::exists(":/aide/icons/aide-light/index.theme"));
    REQUIRE(QFile::exists(
        ":/aide/icons/aide-dark/scalable/actions/application-exit.svg"));
    REQUIRE(
        QFile::exists(":/aide/icons/aide-dark/scalable/actions/edit-find.svg"));
    REQUIRE(QFile::exists(
        ":/aide/icons/aide-light/scalable/actions/edit-find.svg"));
    REQUIRE(QFile::exists(
        ":/aide/icons/aide-dark/scalable/actions/notifications.svg"));
    REQUIRE(QFile::exists(
        ":/aide/icons/aide-light/scalable/actions/notifications.svg"));
}

TEST_CASE("AppearanceManager Light theme uses dark icon set",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    manager.applyAppearance("Light", QApplication::font().family(),
                            QApplication::font().pointSize());
    REQUIRE(QIcon::themeName() == "aide-dark");
}

TEST_CASE("AppearanceManager Dark theme uses light icon set",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    manager.applyAppearance("Dark", QApplication::font().family(),
                            QApplication::font().pointSize());
    REQUIRE(QIcon::themeName() == "aide-light");
}

TEST_CASE(
    "AppearanceManager consumer theme reusing a bundled icon set keeps the "
    "built-in search path",
    "[AppearanceManager]")
{
    // A consumer theme that reuses aIDE's aide-dark icons but registers no
    // search paths of its own must still resolve them from :/aide/icons.
    AppearanceManager manager{std::make_shared<MockSettings>()};
    manager.registerTheme({.name            = "Consumer",
                           .colorScheme     = ColorScheme::Light,
                           .iconThemeName   = "aide-dark",
                           .iconSearchPaths = {}});

    manager.applyAppearance("Consumer", QApplication::font().family(),
                            QApplication::font().pointSize());

    REQUIRE(QIcon::themeName() == "aide-dark");
    REQUIRE(QIcon::themeSearchPaths().contains(":/aide/icons"));
}

TEST_CASE(
    "AppearanceManager System theme icon set matches resolved color scheme",
    "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    manager.applyAppearance("System", QApplication::font().family(),
                            QApplication::font().pointSize());

    const auto scheme = manager.colorScheme();
    const auto* expected =
        (scheme == ColorScheme::Light) ? "aide-dark" : "aide-light";
    REQUIRE(QIcon::themeName() == expected);
}

TEST_CASE("AppearanceManager severityColor", "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};

    SECTION("Light theme returns the light severity tokens")
    {
        manager.applyAppearance("Light", QApplication::font().family(),
                                QApplication::font().pointSize());

        REQUIRE(manager.severityColor(NotificationType::Information) ==
                QColor("#3574f0"));
        REQUIRE(manager.severityColor(NotificationType::Success) ==
                QColor("#369650"));
        REQUIRE(manager.severityColor(NotificationType::Warning) ==
                QColor("#b88400"));
        REQUIRE(manager.severityColor(NotificationType::Error) ==
                QColor("#db5860"));
    }

    SECTION("Dark theme returns the dark severity tokens")
    {
        manager.applyAppearance("Dark", QApplication::font().family(),
                                QApplication::font().pointSize());

        REQUIRE(manager.severityColor(NotificationType::Information) ==
                QColor("#548af7"));
        REQUIRE(manager.severityColor(NotificationType::Success) ==
                QColor("#5fad65"));
        REQUIRE(manager.severityColor(NotificationType::Warning) ==
                QColor("#cba64d"));
        REQUIRE(manager.severityColor(NotificationType::Error) ==
                QColor("#e0707a"));
    }

    SECTION("is re-queried after a theme switch")
    {
        manager.applyAppearance("Light", QApplication::font().family(),
                                QApplication::font().pointSize());
        REQUIRE(manager.severityColor(NotificationType::Error) ==
                QColor("#db5860"));

        manager.applyAppearance("Dark", QApplication::font().family(),
                                QApplication::font().pointSize());
        REQUIRE(manager.severityColor(NotificationType::Error) ==
                QColor("#e0707a"));
    }
}

TEST_CASE("Bundled aide status icons are registered at runtime",
          "[AppearanceManager]")
{
    for (const auto* theme : {"aide-dark", "aide-light"}) {
        for (const auto* icon : {"dialog-information", "emblem-success",
                                 "dialog-warning", "dialog-error"}) {
            const QString path =
                QString(":/aide/icons/%1/scalable/status/%2.svg")
                    .arg(theme, icon);
            REQUIRE(QFile::exists(path));
        }
    }
}

namespace
{
    QString styleSheetAfterApplying(AppearanceManager& manager,
                                    const QString& themeName)
    {
        manager.applyAppearance(themeName, QApplication::font().family(),
                                QApplication::font().pointSize());
        return qApp->styleSheet();
    }
} // namespace

TEST_CASE("AppearanceManager style sheet has no unresolved placeholders",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};

    for (const auto* themeName : {"Light", "Dark", "System"}) {
        const auto styleSheet = styleSheetAfterApplying(manager, themeName);
        INFO(themeName);
        REQUIRE_FALSE(styleSheet.isEmpty());
        REQUIRE_FALSE(styleSheet.contains("${"));
    }
}

TEST_CASE("AppearanceManager Light style sheet uses the Light colour tokens",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    const auto styleSheet = styleSheetAfterApplying(manager, "Light");

    REQUIRE(styleSheet.contains("#2a62a6")); // accent
    REQUIRE(styleSheet.contains("#cbd1db")); // border
    REQUIRE(styleSheet.contains("#8791a1")); // control-border
    REQUIRE(styleSheet.contains("#1f2430")); // text
    REQUIRE(styleSheet.contains("#7b8494")); // text-disabled
    REQUIRE(styleSheet.contains("#fffbe6")); // tooltip
    REQUIRE(styleSheet.contains("#dde2ea")); // surface-hover
}

TEST_CASE("AppearanceManager Dark style sheet uses the Dark colour tokens",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    const auto styleSheet = styleSheetAfterApplying(manager, "Dark");

    REQUIRE(styleSheet.contains("#7fb0e8"));       // accent
    REQUIRE(styleSheet.contains("#343b49"));       // border
    REQUIRE(styleSheet.contains("#5b6577"));       // control-border
    REQUIRE(styleSheet.contains("#e6e9ef"));       // text
    REQUIRE(styleSheet.contains("#6f7a8c"));       // text-disabled
    REQUIRE(styleSheet.contains("#2c3442"));       // tooltip, surface-hover
    REQUIRE_FALSE(styleSheet.contains("#2a62a6")); // no Light accent
}

TEST_CASE("AppearanceManager style sheet resolves metric tokens to pixels",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    const auto styleSheet = styleSheetAfterApplying(manager, "Light");

    REQUIRE(styleSheet.contains("border-radius: 4px")); // radius-control
    REQUIRE(styleSheet.contains("border-radius: 6px")); // radius-popup
    REQUIRE(styleSheet.contains("2px solid #2a62a6"));  // focus ring
    REQUIRE(styleSheet.contains("min-height: 20px"));   // control content
}

TEST_CASE("AppearanceManager style sheet picks the check mark by accent",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};

    const auto light = styleSheetAfterApplying(manager, "Light");
    REQUIRE(light.contains(":/aide/style/check-on-light.svg"));
    REQUIRE_FALSE(light.contains(":/aide/style/check-on-dark.svg"));

    const auto dark = styleSheetAfterApplying(manager, "Dark");
    REQUIRE(dark.contains(":/aide/style/check-on-dark.svg"));
    REQUIRE_FALSE(dark.contains(":/aide/style/check-on-light.svg"));
}

TEST_CASE("AppearanceManager Light palette roles come from the Light tokens",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    manager.applyAppearance("Light", QApplication::font().family(),
                            QApplication::font().pointSize());
    const auto pal = QApplication::palette();

    REQUIRE(pal.color(QPalette::Window) == QColor("#f3f4f7"));
    REQUIRE(pal.color(QPalette::Base) == QColor("#ffffff"));
    REQUIRE(pal.color(QPalette::AlternateBase) == QColor("#f6f7fa"));
    REQUIRE(pal.color(QPalette::Button) == QColor("#e9ecf1"));
    REQUIRE(pal.color(QPalette::Text) == QColor("#1f2430"));
    REQUIRE(pal.color(QPalette::PlaceholderText) == QColor("#566073"));
    REQUIRE(pal.color(QPalette::Link) == QColor("#2a62a6"));
    REQUIRE(pal.color(QPalette::Highlight) == QColor("#2a62a6"));
    REQUIRE(pal.color(QPalette::HighlightedText) == QColor("#ffffff"));
    REQUIRE(pal.color(QPalette::ToolTipBase) == QColor("#fffbe6"));
    REQUIRE(pal.color(QPalette::Midlight) == QColor("#dde2ea"));
    REQUIRE(pal.color(QPalette::Mid) == QColor("#8791a1"));
    REQUIRE(pal.color(QPalette::Dark) == QColor("#cbd1db"));
    REQUIRE(pal.color(QPalette::Disabled, QPalette::Text) == QColor("#7b8494"));
}

TEST_CASE("AppearanceManager Dark palette roles come from the Dark tokens",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    manager.applyAppearance("Dark", QApplication::font().family(),
                            QApplication::font().pointSize());
    const auto pal = QApplication::palette();

    REQUIRE(pal.color(QPalette::Window) == QColor("#1b1f27"));
    REQUIRE(pal.color(QPalette::Base) == QColor("#14171d"));
    REQUIRE(pal.color(QPalette::AlternateBase) == QColor("#1f242d"));
    REQUIRE(pal.color(QPalette::Button) == QColor("#232833"));
    REQUIRE(pal.color(QPalette::Text) == QColor("#e6e9ef"));
    REQUIRE(pal.color(QPalette::PlaceholderText) == QColor("#a3adbd"));
    REQUIRE(pal.color(QPalette::Link) == QColor("#7fb0e8"));
    REQUIRE(pal.color(QPalette::Highlight) == QColor("#3a6ea5"));
    REQUIRE(pal.color(QPalette::HighlightedText) == QColor("#f4f7fb"));
    REQUIRE(pal.color(QPalette::ToolTipBase) == QColor("#2c3442"));
    REQUIRE(pal.color(QPalette::Midlight) == QColor("#2c3442"));
    REQUIRE(pal.color(QPalette::Mid) == QColor("#5b6577"));
    REQUIRE(pal.color(QPalette::Dark) == QColor("#343b49"));
    REQUIRE(pal.color(QPalette::Disabled, QPalette::Text) == QColor("#6f7a8c"));
}

namespace
{
    void applyTheme(AppearanceManager& manager, const QString& themeName)
    {
        manager.applyAppearance(themeName, QApplication::font().family(),
                                QApplication::font().pointSize());
    }

    // Declared Dark, overriding only the accent colour token.
    Theme accentOnlyDarkTheme()
    {
        return {.name            = "Accent Only",
                .colorScheme     = ColorScheme::Dark,
                .colors          = ThemeColors{.accent = QColor("#ff8800")},
                .iconThemeName   = "",
                .iconSearchPaths = {}};
    }
} // namespace

TEST_CASE(
    "AppearanceManager Theme overriding only accent falls back to its "
    "Color Scheme's tokens in the palette",
    "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    manager.registerTheme(accentOnlyDarkTheme());
    applyTheme(manager, "Accent Only");
    const auto pal = QApplication::palette();

    REQUIRE(pal.color(QPalette::Link) == QColor("#ff8800"));
    REQUIRE(pal.color(QPalette::Window) == QColor("#1b1f27"));
    REQUIRE(pal.color(QPalette::Base) == QColor("#14171d"));
    REQUIRE(pal.color(QPalette::Text) == QColor("#e6e9ef"));
    REQUIRE(pal.color(QPalette::Highlight) == QColor("#3a6ea5"));
}

TEST_CASE(
    "AppearanceManager Theme overriding only accent falls back to its "
    "Color Scheme's tokens in the style sheet",
    "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    manager.registerTheme(accentOnlyDarkTheme());
    const auto styleSheet = styleSheetAfterApplying(manager, "Accent Only");

    REQUIRE(styleSheet.contains("2px solid #ff8800")); // overridden accent
    REQUIRE(styleSheet.contains("#343b49"));           // Dark border
    REQUIRE(styleSheet.contains("#e6e9ef"));           // Dark text
    REQUIRE_FALSE(styleSheet.contains("#7fb0e8"));     // no Dark accent
    REQUIRE_FALSE(styleSheet.contains("${"));
}

TEST_CASE("AppearanceManager colorScheme is the Theme's declared scheme",
          "[AppearanceManager]")
{
    // Window colours that would read as light are declared Dark: no
    // luminance heuristic may override the declaration.
    AppearanceManager manager{std::make_shared<MockSettings>()};
    manager.registerTheme({.name        = "Bright but Dark",
                           .colorScheme = ColorScheme::Dark,
                           .colors = ThemeColors{.window = QColor("#ffffff"),
                                                 .base   = QColor("#ffffff")},
                           .iconThemeName   = "",
                           .iconSearchPaths = {}});
    applyTheme(manager, "Bright but Dark");

    REQUIRE(manager.colorScheme() == ColorScheme::Dark);
    REQUIRE(QApplication::palette().color(QPalette::Window) ==
            QColor("#ffffff"));
}

TEST_CASE(
    "AppearanceManager icon set follows a client Theme's declared "
    "Color Scheme",
    "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    manager.registerTheme({.name        = "Client Dark",
                           .colorScheme = ColorScheme::Dark,
                           .colors = ThemeColors{.window = QColor("#ffffff")},
                           .iconThemeName   = "",
                           .iconSearchPaths = {}});
    manager.registerTheme({.name            = "Client Light",
                           .colorScheme     = ColorScheme::Light,
                           .colors          = {},
                           .iconThemeName   = "",
                           .iconSearchPaths = {}});

    applyTheme(manager, "Client Dark");
    REQUIRE(QIcon::themeName() == "aide-light");

    applyTheme(manager, "Client Light");
    REQUIRE(QIcon::themeName() == "aide-dark");
}

TEST_CASE(
    "AppearanceManager System Theme without an OS preference applies "
    "the Light tokens",
    "[AppearanceManager]")
{
    if (QGuiApplication::styleHints()->colorScheme() !=
        Qt::ColorScheme::Unknown) {
        SKIP("the platform reports a colour scheme");
    }

    AppearanceManager manager{std::make_shared<MockSettings>()};
    applyTheme(manager, "Dark");
    applyTheme(manager, "System");

    REQUIRE(manager.colorScheme() == ColorScheme::Light);
    REQUIRE(QApplication::palette().color(QPalette::Window) ==
            QColor("#f3f4f7"));
    REQUIRE(qApp->styleSheet().contains("#2a62a6")); // Light accent
    REQUIRE(QIcon::themeName() == "aide-dark");
}

TEST_CASE(
    "AppearanceManager severityColor returns a Theme's severity "
    "overrides",
    "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    manager.registerTheme(
        {.name            = "Loud Errors",
         .colorScheme     = ColorScheme::Dark,
         .colors          = ThemeColors{.severityError = QColor("#ff0000")},
         .iconThemeName   = "",
         .iconSearchPaths = {}});
    applyTheme(manager, "Loud Errors");

    REQUIRE(manager.severityColor(NotificationType::Error) ==
            QColor("#ff0000"));
    // Not overridden: the Dark default.
    REQUIRE(manager.severityColor(NotificationType::Warning) ==
            QColor("#cba64d"));
}

TEST_CASE("AppearanceManager color returns the active Theme's colour tokens",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};

    applyTheme(manager, "Light");
    REQUIRE(manager.color("accent") == QColor("#2a62a6"));
    REQUIRE(manager.color("text-muted") == QColor("#566073"));
    REQUIRE(manager.color("on-accent") == QColor("#ffffff"));
    REQUIRE(manager.color("severity-info") == QColor("#3574f0"));

    applyTheme(manager, "Dark");
    REQUIRE(manager.color("accent") == QColor("#7fb0e8"));
    REQUIRE(manager.color("surface-hover") == QColor("#2c3442"));
    REQUIRE(manager.color("severity-error") == QColor("#e0707a"));
}

TEST_CASE("AppearanceManager color returns a Theme's overrides",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    manager.registerTheme(accentOnlyDarkTheme());
    applyTheme(manager, "Accent Only");

    REQUIRE(manager.color("accent") == QColor("#ff8800"));
    REQUIRE(manager.color("window") == QColor("#1b1f27"));
}

TEST_CASE("AppearanceManager color of an unknown token is invalid",
          "[AppearanceManager]")
{
    const AppearanceManager manager{std::make_shared<MockSettings>()};
    REQUIRE_FALSE(manager.color("no-such-token").isValid());
}

TEST_CASE("AppearanceManager metric returns the shared metric tokens",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    applyTheme(manager, "Light");

    REQUIRE(manager.metric("space-xs") == 2);
    REQUIRE(manager.metric("space-md") == 8);
    REQUIRE(manager.metric("space-3xl") == 32);
    REQUIRE(manager.metric("radius-control") == 4);
    REQUIRE(manager.metric("radius-popup") == 6);
    REQUIRE(manager.metric("control-height") == 28);
    REQUIRE(manager.metric("focus-width") == 2);
}

TEST_CASE("AppearanceManager metric tokens are shared by every Theme",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    applyTheme(manager, "Dark");

    REQUIRE(manager.metric("radius-control") == 4);
    REQUIRE(manager.metric("control-height") == 28);
}

TEST_CASE("AppearanceManager metric of an unknown token is zero",
          "[AppearanceManager]")
{
    const AppearanceManager manager{std::make_shared<MockSettings>()};
    REQUIRE(manager.metric("no-such-token") == 0);
}

namespace
{
    constexpr int ROUND_RADIUS        = 10;
    constexpr int TALL_CONTROL_HEIGHT = 36;

    // Declared Light, overriding only the control radius metric token.
    Theme roundTheme()
    {
        return {.name        = "Round",
                .colorScheme = ColorScheme::Light,
                .colors      = {},
                .metrics = aide::ThemeMetrics{.radiusControl = ROUND_RADIUS},
                .iconThemeName   = "",
                .iconSearchPaths = {}};
    }
} // namespace

TEST_CASE("AppearanceManager metric returns a Theme's metric overrides",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    manager.registerTheme(roundTheme());
    applyTheme(manager, "Round");

    REQUIRE(manager.metric("radius-control") == 10);
    // Not overridden: the shared defaults.
    REQUIRE(manager.metric("radius-popup") == 6);
    REQUIRE(manager.metric("space-md") == 8);
    REQUIRE(manager.metric("control-height") == 28);
}

TEST_CASE("AppearanceManager style sheet uses a Theme's metric overrides",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    manager.registerTheme(roundTheme());
    const auto styleSheet = styleSheetAfterApplying(manager, "Round");

    REQUIRE(styleSheet.contains("border-radius: 10px"));
    REQUIRE_FALSE(styleSheet.contains("border-radius: 4px"));
    REQUIRE(styleSheet.contains("border-radius: 6px")); // default popup radius
    REQUIRE_FALSE(styleSheet.contains("${"));
}

TEST_CASE("AppearanceManager control height override resizes control content",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    manager.registerTheme({.name        = "Tall",
                           .colorScheme = ColorScheme::Dark,
                           .colors      = {},
                           .metrics = {.controlHeight = TALL_CONTROL_HEIGHT},
                           .iconThemeName   = "",
                           .iconSearchPaths = {}});
    const auto styleSheet = styleSheetAfterApplying(manager, "Tall");

    // control height minus the vertical small padding: 36 - 2 * 4.
    REQUIRE(styleSheet.contains("min-height: 28px"));
    REQUIRE_FALSE(styleSheet.contains("min-height: 20px"));
}

TEST_CASE(
    "AppearanceManager switching back to a built-in Theme restores the "
    "default metrics",
    "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    manager.registerTheme(roundTheme());
    applyTheme(manager, "Round");
    const auto styleSheet = styleSheetAfterApplying(manager, "Dark");

    REQUIRE(manager.metric("radius-control") == 4);
    REQUIRE(styleSheet.contains("border-radius: 4px"));
    REQUIRE_FALSE(styleSheet.contains("border-radius: 10px"));
}
