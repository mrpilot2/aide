#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QColor>
#include <QLabel>
#include <QString>

#include <aide/appearancemanager.hpp>
#include <aide/application.hpp>
#include <aide/mainwindowinterface.hpp>

#include "demoapplication.hpp"

using demo::test::DemoApplication;

namespace
{
    constexpr QRgb LIGHT_DEMO_ACCENT{0x8A4FBF};
    constexpr QRgb DARK_DEMO_ACCENT{0xC39BEA};
    constexpr QRgb DEMO_BLUE_DEMO_ACCENT{0x1A4F9C};

    // Applying a Theme persists it, so every test switches back to System
    // at its end and the next DemoApplication starts from the default.
    void applyTheme(const DemoApplication& demo, const QString& themeName)
    {
        auto& appearance = demo.app.appearanceManager();
        appearance.applyAppearance(themeName, appearance.activeFont().family(),
                                   appearance.activeFont().pointSize());
    }
} // namespace

TEST_CASE("Demo defines the demo-accent Client Token per Color Scheme",
          "[Application][Appearance]")
{
    const DemoApplication demo;
    const auto& appearance = demo.app.appearanceManager();

    applyTheme(demo, "Light");
    REQUIRE(appearance.color("demo-accent") == QColor(LIGHT_DEMO_ACCENT));

    applyTheme(demo, "Dark");
    REQUIRE(appearance.color("demo-accent") == QColor(DARK_DEMO_ACCENT));

    applyTheme(demo, "System");
}

TEST_CASE("Demo Blue overrides the demo-accent Client Token",
          "[Application][Appearance]")
{
    const DemoApplication demo;

    applyTheme(demo, "Demo Blue");

    REQUIRE(demo.app.appearanceManager().color("demo-accent") ==
            QColor(DEMO_BLUE_DEMO_ACCENT));

    applyTheme(demo, "System");
}

TEST_CASE("Demo client QSS styles the workspace description with demo-accent",
          "[Application][Appearance]")
{
    const DemoApplication demo;

    applyTheme(demo, "Light");

    REQUIRE(demo.app.mainWindow()->findChild<QLabel*>("demoDescription") !=
            nullptr);
    const auto styleSheet = qApp->styleSheet();
    REQUIRE(styleSheet.contains("QLabel#demoDescription"));
    REQUIRE(styleSheet.contains(QColor(LIGHT_DEMO_ACCENT).name()));
    REQUIRE_FALSE(styleSheet.contains("${"));

    applyTheme(demo, "System");
}
