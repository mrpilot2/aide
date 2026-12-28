#include <memory>

#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QColor>
#include <QSignalSpy>
#include <QString>

#include <aide/appearancebatch.hpp>
#include <aide/appearancemanager.hpp>
#include <aide/colorscheme.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/stylesheethandle.hpp>
#include <aide/theme.hpp>

#include "mocksettings.hpp"
#include "recordinglogger.hpp"

using aide::AppearanceBatch;
using aide::AppearanceManager;
using aide::ColorScheme;
using aide::HierarchicalId;
using aide::StyleSheetHandle;
using aide::Theme;
using aide::test::MockSettings;
using aide::test::RecordingLogger;

namespace
{
    constexpr auto PLUGIN_THEME   = "Plugin Theme";
    constexpr int OTHER_FONT_SIZE = 17;

    Theme pluginTheme()
    {
        return {.name            = PLUGIN_THEME,
                .colorScheme     = ColorScheme::Dark,
                .colors          = {.accent = QColor("#123456")},
                .iconThemeName   = "",
                .iconSearchPaths = {}};
    }

    void applyTheme(AppearanceManager& manager, const QString& themeName)
    {
        manager.applyAppearance(themeName, QApplication::font().family(),
                                QApplication::font().pointSize());
    }

    QString savedTheme(MockSettings& settings)
    {
        return settings.value(HierarchicalId("Appearance")("Theme")).toString();
    }
} // namespace

TEST_CASE("AppearanceManager removes a Theme that is not active",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    manager.registerTheme(pluginTheme());
    applyTheme(manager, "Light");
    const QSignalSpy applied(&manager, &AppearanceManager::appearanceChanged);

    REQUIRE(manager.removeTheme(PLUGIN_THEME));

    REQUIRE_FALSE(manager.themeNames().contains(PLUGIN_THEME));
    REQUIRE(manager.activeThemeName() == "Light");
    REQUIRE(applied.count() == 0);
}

TEST_CASE("AppearanceManager falls back to System when the active Theme goes",
          "[AppearanceManager]")
{
    auto settings = std::make_shared<MockSettings>();
    AppearanceManager manager{settings};
    manager.registerTheme(pluginTheme());
    applyTheme(manager, PLUGIN_THEME);
    REQUIRE(manager.color("accent") == QColor("#123456"));
    const QSignalSpy applied(&manager, &AppearanceManager::appearanceChanged);

    REQUIRE(manager.removeTheme(PLUGIN_THEME));

    REQUIRE(manager.activeThemeName() == "System");
    REQUIRE(manager.color("accent") != QColor("#123456"));
    REQUIRE(applied.count() == 1);
    REQUIRE(savedTheme(*settings) == PLUGIN_THEME);
}

TEST_CASE("AppearanceManager applies a removed Theme when it is back",
          "[AppearanceManager]")
{
    auto settings = std::make_shared<MockSettings>();
    AppearanceManager manager{settings};
    manager.registerTheme(pluginTheme());
    applyTheme(manager, PLUGIN_THEME);
    manager.removeTheme(PLUGIN_THEME);

    SECTION("if the user picked no other Theme")
    {
        manager.registerTheme(pluginTheme());

        REQUIRE(manager.activeThemeName() == PLUGIN_THEME);
        REQUIRE(manager.color("accent") == QColor("#123456"));
    }

    SECTION("but not if the user picked another one meanwhile")
    {
        applyTheme(manager, "Light");

        manager.registerTheme(pluginTheme());

        REQUIRE(manager.activeThemeName() == "Light");
        REQUIRE(savedTheme(*settings) == "Light");
    }

    SECTION("nor if the user picked the System Theme meanwhile")
    {
        applyTheme(manager, "System");

        manager.registerTheme(pluginTheme());

        REQUIRE(manager.activeThemeName() == "System");
        REQUIRE(savedTheme(*settings) == "System");
    }

    SECTION("also if the user only changed the font meanwhile")
    {
        manager.applyFont(QApplication::font().family(), OTHER_FONT_SIZE);
        REQUIRE(savedTheme(*settings) == PLUGIN_THEME);

        manager.registerTheme(pluginTheme());

        REQUIRE(manager.activeThemeName() == PLUGIN_THEME);
        REQUIRE(manager.activeFont().pointSize() == OTHER_FONT_SIZE);
    }
}

TEST_CASE("AppearanceManager refuses to remove built-in and unknown Themes",
          "[AppearanceManager]")
{
    auto logger = std::make_shared<RecordingLogger>();
    AppearanceManager manager{std::make_shared<MockSettings>(), logger};

    for (const auto* name : {"System", "Light", "Dark", "No Such Theme"}) {
        REQUIRE_FALSE(manager.removeTheme(name));
        REQUIRE(logger->hasWarningMentioning(name));
    }
    REQUIRE(manager.themeNames().size() == 3);
}

TEST_CASE("AppearanceManager announces changes to the registered Themes",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    const QSignalSpy spy(&manager, &AppearanceManager::themesChanged);

    manager.registerTheme(pluginTheme());
    REQUIRE(spy.count() == 1);

    manager.registerTheme(pluginTheme());
    REQUIRE(spy.count() == 1);

    manager.removeTheme(PLUGIN_THEME);
    REQUIRE(spy.count() == 2);

    manager.removeTheme(PLUGIN_THEME);
    REQUIRE(spy.count() == 2);
}

TEST_CASE("AppearanceManager removes a Client Token", "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    applyTheme(manager, "Light");
    manager.defineToken("dps-bar", QColor("#112233"), QColor("#aabbcc"));
    const QSignalSpy applied(&manager, &AppearanceManager::appearanceChanged);

    REQUIRE(manager.removeToken("dps-bar"));

    REQUIRE_FALSE(manager.color("dps-bar").isValid());
    REQUIRE(applied.count() == 1);

    SECTION("so its name can be defined again")
    {
        manager.defineToken("dps-bar", QColor("#445566"), QColor("#ddeeff"));
        REQUIRE(manager.color("dps-bar") == QColor("#445566"));
    }
}

TEST_CASE("AppearanceManager refuses to remove aIDE's and unknown tokens",
          "[AppearanceManager]")
{
    auto logger = std::make_shared<RecordingLogger>();
    AppearanceManager manager{std::make_shared<MockSettings>(), logger};
    const QSignalSpy applied(&manager, &AppearanceManager::appearanceChanged);

    for (const auto* name : {"accent", "radius-control", "no-such-token"}) {
        REQUIRE_FALSE(manager.removeToken(name));
        REQUIRE(logger->hasWarningMentioning(name));
    }
    REQUIRE(manager.color("accent").isValid());
    REQUIRE(applied.count() == 0);
}

TEST_CASE("AppearanceManager removes a style sheet by its handle",
          "[AppearanceManager]")
{
    const QString qss = "QLabel#client { margin: 1px; }";
    AppearanceManager manager{std::make_shared<MockSettings>()};
    applyTheme(manager, "Light");

    // Two identical sheets: the handle, not the text, tells them apart.
    const auto first  = manager.addStyleSheet(qss);
    const auto second = manager.addStyleSheet(qss);
    REQUIRE(qApp->styleSheet().count(qss) == 2);
    const QSignalSpy applied(&manager, &AppearanceManager::appearanceChanged);

    REQUIRE(manager.removeStyleSheet(first));
    REQUIRE(qApp->styleSheet().count(qss) == 1);
    REQUIRE(applied.count() == 1);

    REQUIRE_FALSE(manager.removeStyleSheet(first));
    REQUIRE(qApp->styleSheet().count(qss) == 1);
    REQUIRE(applied.count() == 1);

    REQUIRE(manager.removeStyleSheet(second));
    REQUIRE_FALSE(qApp->styleSheet().contains(qss));
}

TEST_CASE("AppearanceManager ignores a default-constructed style sheet handle",
          "[AppearanceManager]")
{
    auto logger = std::make_shared<RecordingLogger>();
    AppearanceManager manager{std::make_shared<MockSettings>(), logger};
    manager.addStyleSheet("QLabel#client { margin: 1px; }");

    REQUIRE_FALSE(manager.removeStyleSheet(StyleSheetHandle{}));

    REQUIRE(logger->hasWarning());
    REQUIRE(qApp->styleSheet().contains("QLabel#client { margin: 1px; }"));
}

TEST_CASE("AppearanceBatch applies the appearance once for all removals",
          "[AppearanceManager]")
{
    auto logger = std::make_shared<RecordingLogger>();
    AppearanceManager manager{std::make_shared<MockSettings>(), logger};
    manager.registerTheme(pluginTheme());
    manager.defineToken("dps-bar", QColor("#112233"), QColor("#aabbcc"));
    const auto sheet =
        manager.addStyleSheet("QLabel#client { color: ${dps-bar}; }");
    applyTheme(manager, PLUGIN_THEME);
    const QSignalSpy applied(&manager, &AppearanceManager::appearanceChanged);

    {
        const AppearanceBatch batch{manager};
        // The token goes before the sheet that uses it: applying in between
        // would warn about an unknown placeholder.
        manager.removeToken("dps-bar");
        {
            const AppearanceBatch nested{manager};
            manager.removeStyleSheet(sheet);
        }
        manager.removeTheme(PLUGIN_THEME);

        REQUIRE(applied.count() == 0);
    }

    REQUIRE(applied.count() == 1);
    REQUIRE(manager.activeThemeName() == "System");
    REQUIRE(manager.color("accent") != QColor("#123456"));
    REQUIRE_FALSE(qApp->styleSheet().contains("QLabel#client"));
    REQUIRE_FALSE(logger->hasWarning());
}

TEST_CASE("AppearanceBatch without a change applies nothing",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    const QSignalSpy applied(&manager, &AppearanceManager::appearanceChanged);

    {
        const AppearanceBatch batch{manager};
    }

    REQUIRE(applied.count() == 0);
}

TEST_CASE("AppearanceManager reports a Color Scheme change of the fallback",
          "[AppearanceManager]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    // Whichever scheme System resolves to here, the Theme has the other one.
    applyTheme(manager, "System");
    const auto systemScheme = manager.colorScheme();
    auto theme              = pluginTheme();
    theme.colorScheme = systemScheme == ColorScheme::Dark ? ColorScheme::Light
                                                          : ColorScheme::Dark;
    manager.registerTheme(theme);
    applyTheme(manager, PLUGIN_THEME);
    const QSignalSpy spy(&manager, &AppearanceManager::colorSchemeChanged);

    manager.removeTheme(PLUGIN_THEME);

    REQUIRE(spy.count() == 1);
    REQUIRE(manager.colorScheme() == systemScheme);
}

TEST_CASE(
    "AppearanceManager applies a saved Theme registered in a batch once, "
    "at its end",
    "[AppearanceManager]")
{
    auto settings = std::make_shared<MockSettings>();
    settings->setValue(HierarchicalId("Appearance")("Theme"), PLUGIN_THEME);
    AppearanceManager manager{settings};
    REQUIRE(manager.activeThemeName() == "System");
    const QSignalSpy applied(&manager, &AppearanceManager::appearanceChanged);

    {
        const AppearanceBatch batch{manager};
        manager.defineToken("diff-added", QColor("#00ff00"), QColor("#008800"));
        manager.registerTheme(pluginTheme());
        manager.addStyleSheet("QLabel { color: ${diff-added}; }");
        REQUIRE(applied.count() == 0);
    }

    REQUIRE(applied.count() == 1);
    REQUIRE(manager.activeThemeName() == PLUGIN_THEME);
    REQUIRE(manager.color("accent") == QColor("#123456"));
    REQUIRE(manager.colorScheme() == ColorScheme::Dark);
    REQUIRE(qApp->styleSheet().contains("QLabel { color: #008800; }"));
}
