#include "aide/appearancemanager.hpp"

#include <algorithm>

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
    std::shared_ptr<SettingsInterface> settings, LoggerPtr logger,
    QObject* parent)
    : AppearanceManager(std::move(settings), std::move(logger),
                        AppearanceRegistrations{}, parent)
{}

AppearanceManager::AppearanceManager(
    std::shared_ptr<SettingsInterface> settings, LoggerPtr logger,
    const AppearanceRegistrations& startup, QObject* parent)
    : QObject(parent)
    , m_settings(std::move(settings))
    , m_logger(std::move(logger))
{
    qInitResources_icon_themes();

    // System's declared scheme is unused: it follows the OS preference.
    // Built-ins leave iconThemeName empty, which selects the bundled icon set
    // matching the Color Scheme.
    m_themes.push_back({.name            = SYSTEM_THEME_NAME,
                        .colorScheme     = ColorScheme::Light,
                        .colors          = {},
                        .iconThemeName   = "",
                        .iconSearchPaths = {BUILTIN_ICON_SEARCH_PATH}});
    m_themes.push_back({.name            = LIGHT_THEME_NAME,
                        .colorScheme     = ColorScheme::Light,
                        .colors          = {},
                        .iconThemeName   = "",
                        .iconSearchPaths = {BUILTIN_ICON_SEARCH_PATH}});
    m_themes.push_back({.name            = DARK_THEME_NAME,
                        .colorScheme     = ColorScheme::Dark,
                        .colors          = {},
                        .iconThemeName   = "",
                        .iconSearchPaths = {BUILTIN_ICON_SEARCH_PATH}});

    // Everything the client registered up front is in place before the one
    // apply below, so the persisted Theme (a client Theme too) is applied
    // once, completely.
    for (const auto& token : startup.clientTokens) {
        addClientToken(token);
    }
    m_clientStyleSheets.append(startup.styleSheets);
    for (const auto& theme : startup.themes) {
        addTheme(theme);
    }

    restoreFromSettings();
}

void AppearanceManager::registerTheme(Theme theme)
{
    const auto themeName = theme.name;
    if (addTheme(std::move(theme))) { honorPersistedThemeIfPending(themeName); }
}

bool AppearanceManager::addTheme(Theme theme)
{
    if (findTheme(theme.name) != nullptr) {
        warn("ignoring duplicate Theme name '{}'", theme.name.toStdString());
        return false;
    }
    m_themes.push_back(std::move(theme));
    return true;
}

void AppearanceManager::honorPersistedThemeIfPending(const QString& themeName)
{
    // When the constructor ran restoreFromSettings() this theme may not have
    // existed yet (clients register themes after the manager is built), so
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
    auto* theme = findTheme(themeName);
    if (theme == nullptr) {
        warn("ignoring icon search path '{}' for unknown Theme '{}'",
             searchPath.toStdString(), themeName.toStdString());
        return;
    }
    theme->iconSearchPaths.append(searchPath);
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
    return m_activeScheme;
}

QColor AppearanceManager::severityColor(NotificationType type) const
{
    switch (type) {
    case NotificationType::Success:
        return m_activeColors.severitySuccess;
    case NotificationType::Warning:
        return m_activeColors.severityWarning;
    case NotificationType::Error:
        return m_activeColors.severityError;
    case NotificationType::Information:
    default:
        return m_activeColors.severityInfo;
    }
}

QColor AppearanceManager::color(const QString& tokenName) const
{
    const auto name = tokenName.toStdString();
    for (const auto& token : aide::design::colorTokenFields<QColor>()) {
        if (name == token.first) { return m_activeColors.*(token.second); }
    }
    const auto client = m_activeClientColors.constFind(tokenName);
    if (client != m_activeClientColors.cend()) { return *client; }
    warn("unknown colour token '{}'", name);
    return {};
}

void AppearanceManager::defineToken(const QString& name,
                                    const QColor& lightValue,
                                    const QColor& darkValue)
{
    if (!addClientToken(
            {.name = name, .light = lightValue, .dark = darkValue})) {
        return;
    }

    if (const auto* theme = findTheme(m_activeThemeName)) {
        applyTheme(*theme);
    }
    emit appearanceChanged();
}

bool AppearanceManager::addClientToken(const ClientTokenDefinition& token)
{
    const auto& name       = token.name;
    const auto stdName     = name.toStdString();
    const auto isAideToken = std::ranges::any_of(
        aide::design::colorTokenFields<QColor>(),
        [&stdName](const auto& token) { return token.first == stdName; });
    const auto isMetricToken = std::ranges::any_of(
        aide::design::metricTokenFields<int>(),
        [&stdName](const auto& token) { return token.first == stdName; });
    const auto isClientToken = std::ranges::any_of(
        m_clientTokens,
        [&name](const auto& existing) { return existing.name == name; });
    if (isAideToken || isMetricToken) {
        warn("Client Token '{}' collides with an aIDE token; ignored", stdName);
        return false;
    }
    if (isClientToken) {
        warn("Client Token '{}' is already defined; ignored", stdName);
        return false;
    }

    m_clientTokens.push_back(token);
    return true;
}

void AppearanceManager::addStyleSheet(const QString& qss)
{
    m_clientStyleSheets.append(qss);

    if (const auto* theme = findTheme(m_activeThemeName)) {
        applyTheme(*theme);
    }
    emit appearanceChanged();
}

int AppearanceManager::metric(const QString& tokenName) const
{
    const auto name = tokenName.toStdString();
    for (const auto& token : aide::design::metricTokenFields<int>()) {
        if (name == token.first) { return m_activeMetrics.*(token.second); }
    }
    warn("unknown metric token '{}'", name);
    return 0;
}

void AppearanceManager::applyAppearance(const QString& themeName,
                                        const QString& fontFamily,
                                        int fontSizePoints)
{
    const auto* theme = findTheme(themeName);
    if (theme == nullptr) {
        warn("ignoring unknown Theme '{}'; keeping '{}'",
             themeName.toStdString(), m_activeThemeName.toStdString());
        return;
    }

    const auto oldScheme = colorScheme();

    m_activeThemeName = themeName;
    m_activeFont      = QFont{fontFamily, fontSizePoints};

    applyTheme(*theme);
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

void AppearanceManager::applyTheme(const Theme& theme)
{
    // The System Theme follows the OS light/dark preference, rendered with
    // the aIDE Design Tokens; Light when the platform reports none.
    m_activeScheme = theme.colorScheme;
    if (theme.name == SYSTEM_THEME_NAME) {
        m_activeScheme = (QGuiApplication::styleHints()->colorScheme() ==
                          Qt::ColorScheme::Dark)
                             ? ColorScheme::Dark
                             : ColorScheme::Light;
    }
    m_activeColors  = aide::design::resolveColors(m_activeScheme, theme.colors);
    m_activeMetrics = aide::design::resolveMetrics(theme.metrics);

    m_activeClientColors.clear();
    for (const auto& token : m_clientTokens) {
        const auto schemeValue =
            (m_activeScheme == ColorScheme::Dark) ? token.dark : token.light;
        m_activeClientColors.insert(
            token.name, theme.clientColors.value(token.name, schemeValue));
    }

    QApplication::setPalette(aide::design::paletteFor(m_activeColors));
    const auto styleSheet = aide::design::applicationStyleSheet(
        m_activeColors, m_activeMetrics, m_activeClientColors,
        m_clientStyleSheets);
    for (const auto& name : styleSheet.unknownPlaceholders) {
        warn("unknown placeholder '${{{}}}' in style sheet; left unresolved",
             name.toStdString());
    }
    qApp->setStyleSheet(styleSheet.text);
    applyIconSettings(theme, m_activeScheme);
}

// static
void AppearanceManager::applyIconSettings(const Theme& theme,
                                          ColorScheme scheme)
{
    // The bundled icon tone is the inverse of the scheme: dark glyphs on a
    // light UI.
    QString iconThemeName = theme.iconThemeName;
    if (iconThemeName.isEmpty()) {
        iconThemeName =
            (scheme == ColorScheme::Light) ? DARK_ICON_THEME : LIGHT_ICON_THEME;
    }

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

    if (!baseline.themeName.isEmpty() && baseline.themeName != iconThemeName) {
        QIcon::setFallbackThemeName(baseline.themeName);
    }
    QIcon::setThemeName(iconThemeName);

    // Keep the built-in resource path searchable so client themes that
    // reuse aIDE's bundled aide-dark / aide-light icon themes resolve even
    // when they register no icon search paths of their own.
    if (!searchPaths.contains(BUILTIN_ICON_SEARCH_PATH)) {
        searchPaths.append(BUILTIN_ICON_SEARCH_PATH);
    }

    QIcon::setThemeSearchPaths(searchPaths);
}

Theme* AppearanceManager::findTheme(const QString& name)
{
    const auto it = std::ranges::find_if(
        m_themes,
        [&name](const auto& thm) noexcept { return thm.name == name; });
    return (it != m_themes.end()) ? &*it : nullptr;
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
    QApplication::setFont(m_activeFont);

    updateSystemThemeConnection();
}

void AppearanceManager::reapplySystemTheme()
{
    const auto oldScheme    = colorScheme();
    const auto* systemTheme = findTheme(SYSTEM_THEME_NAME);
    if (systemTheme == nullptr) { return; }
    applyTheme(*systemTheme);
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
