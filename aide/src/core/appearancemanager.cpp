#include "aide/appearancemanager.hpp"

#include <algorithm>
#include <stdexcept>

#include <QApplication>
#include <QColor>
#include <QGuiApplication>
#include <QIcon>
#include <QStyleHints>

#include "aide/hierarchicalid.hpp"
#include "aide/notificationtype.hpp"
#include "aide/settingsinterface.hpp"
#include "designtokens.hpp"
#include "platformiconbaseline.hpp"
#include "stylesheet.hpp"

namespace
{
    constexpr auto SYSTEM_THEME_NAME        = "System";
    constexpr auto LIGHT_THEME_NAME         = "Light";
    constexpr auto DARK_THEME_NAME          = "Dark";
    constexpr auto LIGHT_ICON_THEME         = "aide-light";
    constexpr auto DARK_ICON_THEME          = "aide-dark";
    constexpr auto BUILTIN_ICON_SEARCH_PATH = ":/aide/icons";

    constexpr double LUMINANCE_LIGHT_THRESHOLD = 0.5;

    // Severity colour tokens (locked in #156): left-stripe colour, re-queried
    // on theme switch, shared with the matching icon glyph fill.
    namespace scLight
    {
        constexpr int INFO_R    = 0x35;
        constexpr int INFO_G    = 0x74;
        constexpr int INFO_B    = 0xf0;
        constexpr int SUCCESS_R = 0x36;
        constexpr int SUCCESS_G = 0x96;
        constexpr int SUCCESS_B = 0x50;
        constexpr int WARNING_R = 0xb8;
        constexpr int WARNING_G = 0x84;
        constexpr int WARNING_B = 0x00;
        constexpr int ERROR_R   = 0xdb;
        constexpr int ERROR_G   = 0x58;
        constexpr int ERROR_B   = 0x60;
    } // namespace scLight

    namespace scDark
    {
        constexpr int INFO_R    = 0x54;
        constexpr int INFO_G    = 0x8a;
        constexpr int INFO_B    = 0xf7;
        constexpr int SUCCESS_R = 0x5f;
        constexpr int SUCCESS_G = 0xad;
        constexpr int SUCCESS_B = 0x65;
        constexpr int WARNING_R = 0xcb;
        constexpr int WARNING_G = 0xa6;
        constexpr int WARNING_B = 0x4d;
        constexpr int ERROR_R   = 0xe0;
        constexpr int ERROR_G   = 0x70;
        constexpr int ERROR_B   = 0x7a;
    } // namespace scDark

    struct SettingsKeys
    {
        aide::HierarchicalId theme =
            aide::HierarchicalId("Appearance")("Theme");
        aide::HierarchicalId fontFamily =
            aide::HierarchicalId("Appearance")("Font")("Family");
        aide::HierarchicalId fontSize =
            aide::HierarchicalId("Appearance")("Font")("Size");
    };

    const SettingsKeys& settingsKeys()
    {
        try {
            static const SettingsKeys keys;
            return keys;
        }
        catch (...) {
            std::terminate();
        }
    }
} // namespace

using aide::AppearanceManager;
using aide::ColorScheme;
using aide::NotificationType;
using aide::Theme;

// Forces the icon_themes.qrc resource object (compiled into AideCore) to be
// linked and self-registered even in a static build, so :/aide/icons is
// available whenever AppearanceManager activates the aide-dark / aide-light
// themes. Declared at global scope: the generated symbol is not namespaced.
extern int qInitResources_icon_themes();

AppearanceManager::AppearanceManager(
    std::shared_ptr<SettingsInterface> settings, QObject* parent)
    : QObject(parent)
    , m_settings(std::move(settings))
{
    qInitResources_icon_themes();

    m_themes.push_back({.name            = SYSTEM_THEME_NAME,
                        .palette         = QPalette{},
                        .iconThemeName   = "",
                        .iconSearchPaths = {BUILTIN_ICON_SEARCH_PATH}});
    m_themes.push_back({.name            = LIGHT_THEME_NAME,
                        .palette         = lightPalette(),
                        .iconThemeName   = DARK_ICON_THEME,
                        .iconSearchPaths = {BUILTIN_ICON_SEARCH_PATH}});
    m_themes.push_back({.name            = DARK_THEME_NAME,
                        .palette         = darkPalette(),
                        .iconThemeName   = LIGHT_ICON_THEME,
                        .iconSearchPaths = {BUILTIN_ICON_SEARCH_PATH}});

    restoreFromSettings();
}

void AppearanceManager::registerTheme(Theme theme)
{
    const auto isDuplicate =
        std::ranges::any_of(m_themes, [&theme](const auto& existing) noexcept {
            return existing.name == theme.name;
        });
    if (isDuplicate) {
        throw std::invalid_argument(
            "AppearanceManager: duplicate theme name '" +
            theme.name.toStdString() + "'");
    }
    const auto themeName = theme.name;
    m_themes.push_back(std::move(theme));

    honorPersistedThemeIfPending(themeName);
}

void AppearanceManager::honorPersistedThemeIfPending(const QString& themeName)
{
    // When the constructor ran restoreFromSettings() this theme may not have
    // existed yet (consumers register themes after the manager is built), so
    // the persisted selection fell back to the default. Now that the theme is
    // available, honor the user's stored choice.
    const QString savedTheme =
        m_settings->value(settingsKeys().theme, QString{SYSTEM_THEME_NAME})
            .toString();
    if (savedTheme != themeName || m_activeThemeName == savedTheme) { return; }

    const auto appFont = QApplication::font();
    const QString family =
        m_settings
            ->value(settingsKeys().fontFamily,
                    aide::design::preferredBodyFamily(appFont.family()))
            .toString();
    const int size =
        m_settings->value(settingsKeys().fontSize, appFont.pointSize()).toInt();

    applyAppearance(savedTheme, family, size);
}

void AppearanceManager::addIconSearchPath(const QString& themeName,
                                          const QString& searchPath)
{
    findTheme(themeName).iconSearchPaths.append(searchPath);
}

QStringList AppearanceManager::themeNames() const
{
    QStringList names;
    names.reserve(static_cast<QStringList::size_type>(m_themes.size()));
    for (const auto& theme : m_themes) {
        names << theme.name;
    }
    return names;
}

QString AppearanceManager::activeThemeName() const
{
    return m_activeThemeName;
}

QFont AppearanceManager::activeFont() const
{
    return m_activeFont;
}

ColorScheme AppearanceManager::colorScheme() const
{
    if (m_activeThemeName == SYSTEM_THEME_NAME) {
        return schemeFromPalette(QApplication::palette());
    }
    return schemeFromPalette(findTheme(m_activeThemeName).palette);
}

QColor AppearanceManager::severityColor(NotificationType type) const
{
    const auto pick = [isDark = colorScheme() == ColorScheme::Dark](
                          int lightR, int lightG, int lightB, int darkR,
                          int darkG, int darkB) {
        return isDark ? QColor(darkR, darkG, darkB)
                      : QColor(lightR, lightG, lightB);
    };

    switch (type) {
    case NotificationType::Success:
        return pick(scLight::SUCCESS_R, scLight::SUCCESS_G, scLight::SUCCESS_B,
                    scDark::SUCCESS_R, scDark::SUCCESS_G, scDark::SUCCESS_B);
    case NotificationType::Warning:
        return pick(scLight::WARNING_R, scLight::WARNING_G, scLight::WARNING_B,
                    scDark::WARNING_R, scDark::WARNING_G, scDark::WARNING_B);
    case NotificationType::Error:
        return pick(scLight::ERROR_R, scLight::ERROR_G, scLight::ERROR_B,
                    scDark::ERROR_R, scDark::ERROR_G, scDark::ERROR_B);
    case NotificationType::Information:
    default:
        return pick(scLight::INFO_R, scLight::INFO_G, scLight::INFO_B,
                    scDark::INFO_R, scDark::INFO_G, scDark::INFO_B);
    }
}

void AppearanceManager::applyAppearance(const QString& themeName,
                                        const QString& fontFamily,
                                        int fontSizePoints)
{
    const auto& theme = findTheme(themeName);

    const auto oldScheme = colorScheme();

    m_activeThemeName = themeName;
    m_activeFont      = QFont{fontFamily, fontSizePoints};

    applyTheme(theme);
    applyIconSettings(theme);
    QApplication::setFont(m_activeFont);

    m_settings->setValue(settingsKeys().theme, themeName);
    m_settings->setValue(settingsKeys().fontFamily, fontFamily);
    m_settings->setValue(settingsKeys().fontSize, fontSizePoints);

    const auto newScheme = colorScheme();
    // cppcheck-suppress knownConditionTrueFalse
    if (newScheme != oldScheme) { emit colorSchemeChanged(newScheme); }
    emit appearanceChanged();

    updateSystemThemeConnection();
}

// static
QPalette AppearanceManager::lightPalette()
{
    return aide::design::paletteFor(aide::design::LIGHT);
}

// static
QPalette AppearanceManager::darkPalette()
{
    return aide::design::paletteFor(aide::design::DARK);
}

// static
ColorScheme AppearanceManager::schemeFromPalette(const QPalette& palette)
{
    const auto bg    = palette.color(QPalette::Window);
    const auto red   = static_cast<double>(bg.redF());
    const auto green = static_cast<double>(bg.greenF());
    const auto blue  = static_cast<double>(bg.blueF());
    const double lum = (0.2126 * red) + (0.7152 * green) + (0.0722 * blue);
    return lum > LUMINANCE_LIGHT_THRESHOLD ? ColorScheme::Light
                                           : ColorScheme::Dark;
}

// static
void AppearanceManager::applyTheme(const Theme& theme)
{
    // Built-in Themes are defined by Design Tokens. Palette-defined Themes
    // (client Themes, System without an OS preference) are read back into
    // tokens so the style sheet is always resolved from tokens.
    QPalette palette = theme.palette;
    auto colors      = aide::design::colorsFromPalette(theme.palette);
    if (theme.name == LIGHT_THEME_NAME) {
        colors = aide::design::LIGHT;
    } else if (theme.name == DARK_THEME_NAME) {
        colors = aide::design::DARK;
    } else if (theme.name == SYSTEM_THEME_NAME) {
        // "System" follows the OS light/dark preference but is rendered with
        // the aIDE Design Tokens. When the platform does not report a
        // preference, fall back to the untouched platform palette.
        switch (QGuiApplication::styleHints()->colorScheme()) {
        case Qt::ColorScheme::Dark:
            colors  = aide::design::DARK;
            palette = darkPalette();
            break;
        case Qt::ColorScheme::Light:
            colors  = aide::design::LIGHT;
            palette = lightPalette();
            break;
        case Qt::ColorScheme::Unknown:
        default:
            palette = QPalette{};
            colors  = aide::design::colorsFromPalette(palette);
            break;
        }
    }
    QApplication::setPalette(palette);
    qApp->setStyleSheet(aide::design::applicationStyleSheet(colors));
}

// static
void AppearanceManager::applyIconSettings(const Theme& theme)
{
    QString iconThemeName = theme.iconThemeName;
    if (theme.name == SYSTEM_THEME_NAME) {
        const auto scheme = schemeFromPalette(QApplication::palette());
        iconThemeName =
            (scheme == ColorScheme::Light) ? DARK_ICON_THEME : LIGHT_ICON_THEME;
    }

    if (!iconThemeName.isEmpty()) {
        // The platform icon theme and its search paths, captured once before
        // AppearanceManager first overrides them (see
        // platformiconbaseline.hpp). QIcon::setThemeSearchPaths() replaces the
        // list, so without this the platform icon directories
        // (/usr/share/icons, …) become unreachable. Keeping them — plus a
        // fallback theme — lets icons the bundled aide-* themes don't provide
        // still resolve. The most visible case is the window-*-symbolic icons
        // the Wayland client-side decoration draws its title-bar buttons from.
        const auto& baseline = platformIconBaseline();

        QStringList searchPaths = theme.iconSearchPaths;
        for (const auto& path : baseline.searchPaths) {
            if (!searchPaths.contains(path)) { searchPaths.append(path); }
        }

        if (!baseline.themeName.isEmpty() &&
            baseline.themeName != iconThemeName) {
            QIcon::setFallbackThemeName(baseline.themeName);
        }
        QIcon::setThemeName(iconThemeName);

        // Keep the built-in resource path searchable so consumer themes that
        // reuse aIDE's bundled aide-dark / aide-light icon themes resolve even
        // when they register no icon search paths of their own.
        if (!searchPaths.contains(BUILTIN_ICON_SEARCH_PATH)) {
            searchPaths.append(BUILTIN_ICON_SEARCH_PATH);
        }

        QIcon::setThemeSearchPaths(searchPaths);
    }
}

Theme& AppearanceManager::findTheme(const QString& name)
{
    const auto it = std::ranges::find_if(
        m_themes,
        [&name](const auto& thm) noexcept { return thm.name == name; });
    if (it == m_themes.end()) {
        throw std::invalid_argument("AppearanceManager: unknown theme '" +
                                    name.toStdString() + "'");
    }
    return *it;
}

const Theme& AppearanceManager::findTheme(const QString& name) const
{
    const auto it = std::ranges::find_if(
        m_themes,
        [&name](const auto& thm) noexcept { return thm.name == name; });
    if (it == m_themes.end()) {
        throw std::invalid_argument("AppearanceManager: unknown theme '" +
                                    name.toStdString() + "'");
    }
    return *it;
}

void AppearanceManager::restoreFromSettings()
{
    const auto appFont = QApplication::font();
    const QString savedTheme =
        m_settings->value(settingsKeys().theme, QString{SYSTEM_THEME_NAME})
            .toString();
    const QString family =
        m_settings
            ->value(settingsKeys().fontFamily,
                    aide::design::preferredBodyFamily(appFont.family()))
            .toString();
    const int size =
        m_settings->value(settingsKeys().fontSize, appFont.pointSize()).toInt();

    const auto it =
        std::ranges::find_if(m_themes, [&savedTheme](const auto& thm) noexcept {
            return thm.name == savedTheme;
        });
    const auto& theme = (it != m_themes.end()) ? *it : m_themes.front();

    m_activeThemeName = theme.name;
    m_activeFont      = QFont{family, size};

    applyTheme(theme);
    applyIconSettings(theme);
    QApplication::setFont(m_activeFont);

    updateSystemThemeConnection();
}

void AppearanceManager::reapplySystemTheme()
{
    const auto oldScheme    = colorScheme();
    const auto& systemTheme = findTheme(SYSTEM_THEME_NAME);
    applyTheme(systemTheme);
    applyIconSettings(systemTheme);
    const auto newScheme = colorScheme();
    // cppcheck-suppress knownConditionTrueFalse
    if (newScheme != oldScheme) { emit colorSchemeChanged(newScheme); }
    emit appearanceChanged();
}

void AppearanceManager::updateSystemThemeConnection()
{
    auto* hints = QGuiApplication::styleHints();
    if (m_activeThemeName == SYSTEM_THEME_NAME) {
        connect(hints, &QStyleHints::colorSchemeChanged, this,
                &AppearanceManager::onOsColorSchemeChanged,
                Qt::UniqueConnection);
    } else {
        disconnect(hints, &QStyleHints::colorSchemeChanged, this,
                   &AppearanceManager::onOsColorSchemeChanged);
    }
}

void AppearanceManager::onOsColorSchemeChanged()
{
    reapplySystemTheme();
}
