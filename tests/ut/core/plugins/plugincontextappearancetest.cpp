#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QColor>
#include <QSignalSpy>
#include <QString>

#include <aide/appearancemanager.hpp>
#include <aide/colorscheme.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/plugincontext.hpp>
#include <aide/theme.hpp>

#include "inmemorypluginloader.hpp"
#include "plugincontextfixture.hpp"

using aide::AppearanceManager;
using aide::ColorScheme;
using aide::HierarchicalId;
using aide::PluginContext;
using aide::PluginState;
using aide::Theme;
using aide::test::InMemoryPlugin;
using aide::test::PluginContextFixture;

namespace
{
    constexpr auto MIDNIGHT = "Midnight";
    constexpr auto STYLE    = "QLabel#model { color: ${model-name}; }";
    constexpr auto RESOLVED = "QLabel#model { color: #0000aa; }";

    struct AppearanceFixture : PluginContextFixture
    {
        // Adds the Theme Midnight, the Client Token model-name and a style
        // sheet that uses it.
        static void contributeAppearance(PluginContext& given)
        {
            auto& appearance = given.appearance();
            appearance.defineToken("model-name", QColor("#000088"),
                                   QColor("#0000aa"));
            appearance.registerTheme(midnight());
            appearance.addStyleSheet(STYLE);
        }

        [[nodiscard]] static Theme midnight()
        {
            return {.name            = MIDNIGHT,
                    .colorScheme     = ColorScheme::Dark,
                    .colors          = {.accent = QColor("#123456")},
                    .iconThemeName   = "",
                    .iconSearchPaths = {}};
        }

        void saveTheme(const QString& name) const
        {
            appearanceSettings->setValue(HierarchicalId("Appearance")("Theme"),
                                         name);
        }

        [[nodiscard]] QString savedTheme() const
        {
            return appearanceSettings
                ->value(HierarchicalId("Appearance")("Theme"))
                .toString();
        }

        [[nodiscard]] bool isAppearanceRemoved() const
        {
            return !appearance.themeNames().contains(MIDNIGHT) &&
                   !appearance.color("model-name").isValid() &&
                   !qApp->styleSheet().contains("QLabel#model");
        }

        void applyTheme(const QString& name)
        {
            appearance.applyAppearance(name, QApplication::font().family(),
                                       QApplication::font().pointSize());
        }
    };
} // namespace

TEST_CASE_METHOD(AppearanceFixture,
                 "A saved Theme of a plugin is applied once, when the plugin "
                 "registers it",
                 "[Plugins][PluginContext]")
{
    saveTheme(MIDNIGHT);
    REQUIRE(appearance.activeThemeName() == "System");
    const QSignalSpy applied(&appearance,
                             &AppearanceManager::appearanceChanged);

    run([](PluginContext& given) { contributeAppearance(given); });

    REQUIRE(applied.count() == 1);
    REQUIRE(appearance.activeThemeName() == MIDNIGHT);
    REQUIRE(appearance.color("accent") == QColor("#123456"));
    REQUIRE(qApp->styleSheet().contains(RESOLVED));
}

TEST_CASE_METHOD(AppearanceFixture,
                 "A plugin's Themes, Client Tokens and style sheets are "
                 "removed after stop(), applied once",
                 "[Plugins][PluginContext]")
{
    bool removedWhenDestroyed{false};
    InMemoryPlugin plugin;
    plugin.onDestroy = [&] {
        removedWhenDestroyed = isAppearanceRemoved();
    };
    run([](PluginContext& given) { contributeAppearance(given); }, plugin);
    applyTheme(MIDNIGHT);
    const QSignalSpy applied(&appearance,
                             &AppearanceManager::appearanceChanged);

    manager->stopPlugins();

    REQUIRE(removedWhenDestroyed);
    REQUIRE(applied.count() == 1);
    REQUIRE(appearance.activeThemeName() == "System");
    REQUIRE(savedTheme() == MIDNIGHT);
}

TEST_CASE_METHOD(AppearanceFixture,
                 "The active Theme of a plugin is back when the plugin runs "
                 "again",
                 "[Plugins][PluginContext]")
{
    run([](PluginContext& given) { contributeAppearance(given); });
    applyTheme(MIDNIGHT);
    manager->stopPlugins();

    manager = createManager();
    REQUIRE(manager->startPlugins().empty());

    REQUIRE(appearance.activeThemeName() == MIDNIGHT);
}

TEST_CASE_METHOD(AppearanceFixture,
                 "Theme and token names in use stay with their first "
                 "registration",
                 "[Plugins][PluginContext]")
{
    appearance.registerTheme(midnight());
    appearance.defineToken("model-name", QColor("#ff0000"), QColor("#ff0000"));
    run();

    REQUIRE_FALSE(context->appearance().registerTheme(midnight()));
    REQUIRE_FALSE(context->appearance().defineToken(
        "model-name", QColor("#000088"), QColor("#0000aa")));
    REQUIRE_FALSE(context->appearance().defineToken("accent", QColor("#000088"),
                                                    QColor("#0000aa")));

    REQUIRE(appearance.color("model-name") == QColor("#ff0000"));
    REQUIRE(logger->hasErrorMentioning("com.acme.a"));
    REQUIRE(logger->hasErrorMentioning(MIDNIGHT));
    REQUIRE(logger->hasErrorMentioning("model-name"));
    REQUIRE(record(*manager, "com.acme.a").state == PluginState::Running);

    // The client's stay when the plugin stops.
    manager->stopPlugins();
    REQUIRE(appearance.themeNames().contains(MIDNIGHT));
    REQUIRE(appearance.color("model-name") == QColor("#ff0000"));
}

TEST_CASE_METHOD(AppearanceFixture,
                 "A plugin can't remove the client's Themes, tokens and style "
                 "sheets",
                 "[Plugins][PluginContext]")
{
    appearance.registerTheme(midnight());
    appearance.defineToken("model-name", QColor("#000088"), QColor("#0000aa"));
    const auto clientSheet = appearance.addStyleSheet(STYLE);
    run();

    REQUIRE_FALSE(context->appearance().removeTheme(MIDNIGHT));
    REQUIRE_FALSE(context->appearance().removeToken("model-name"));
    REQUIRE_FALSE(context->appearance().removeStyleSheet(clientSheet));

    REQUIRE(appearance.themeNames().contains(MIDNIGHT));
    REQUIRE(appearance.color("model-name").isValid());
    REQUIRE(qApp->styleSheet().contains("QLabel#model"));
    REQUIRE(logger->hasErrorMentioning(MIDNIGHT));
}

TEST_CASE_METHOD(AppearanceFixture,
                 "A plugin can remove its own appearance while it runs",
                 "[Plugins][PluginContext]")
{
    run();
    auto& own = context->appearance();
    own.defineToken("model-name", QColor("#000088"), QColor("#0000aa"));
    own.registerTheme(midnight());
    const auto sheet = own.addStyleSheet(STYLE);

    REQUIRE(own.removeStyleSheet(sheet));
    REQUIRE(own.removeTheme(MIDNIGHT));
    REQUIRE(own.removeToken("model-name"));

    REQUIRE(isAppearanceRemoved());
    REQUIRE_FALSE(own.removeStyleSheet(sheet));
}
