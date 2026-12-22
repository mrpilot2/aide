#ifndef AIDE_APPEARANCE_MANAGER_HPP
#define AIDE_APPEARANCE_MANAGER_HPP

#include <memory>
#include <vector>

#include <QColor>
#include <QFont>
#include <QHash>
#include <QObject>
#include <QStringList>

#include <aide/aidecore_export.h>
#include <aide/appearanceregistrations.hpp>
#include <aide/colorscheme.hpp>
#include <aide/loggerinterface.hpp>
#include <aide/notificationtype.hpp>
#include <aide/theme.hpp>
#include <aide/themetokens.hpp>

namespace aide
{
    class SettingsInterface;

    class AIDECORE_EXPORT AppearanceManager : public QObject
    {
        Q_OBJECT

    public:
        /**
         * Misuse of the API (duplicate or unknown Theme names, unknown token
         * names) never throws: it logs a warning through \p logger and
         * degrades gracefully. A null \p logger drops the warnings.
         */
        explicit AppearanceManager(std::shared_ptr<SettingsInterface> settings,
                                   LoggerPtr logger = nullptr,
                                   QObject* parent  = nullptr);

        /**
         * @brief Registers \p startup (Client Tokens, client QSS, Themes)
         * before applying anything, then applies the persisted Theme once,
         * so a persisted client Theme is active without first applying a
         * fallback Theme.
         *
         * Invalid registrations log warnings as the corresponding runtime
         * calls do.
         */
        AppearanceManager(std::shared_ptr<SettingsInterface> settings,
                          LoggerPtr logger,
                          const AppearanceRegistrations& startup,
                          QObject* parent = nullptr);

        void registerTheme(Theme theme);
        void addIconSearchPath(const QString& themeName,
                               const QString& searchPath);

        [[nodiscard]] QStringList themeNames() const;
        // cppcheck-suppress returnByReference
        [[nodiscard]] QString activeThemeName() const;
        [[nodiscard]] QFont activeFont() const;
        [[nodiscard]] ColorScheme colorScheme() const;
        [[nodiscard]] QColor severityColor(NotificationType type) const;

        /**
         * @brief The active Theme's value of the colour Design Token
         * \p tokenName (kebab-case, e.g. `"accent"`, `"severity-error"`).
         *
         * Logs a warning and returns an invalid QColor for an unknown
         * token name.
         */
        [[nodiscard]] QColor color(const QString& tokenName) const;

        /**
         * @brief The active Theme's value, in pixels, of the metric Design
         * Token \p tokenName (e.g. `"radius-control"`, `"space-md"`).
         *
         * Logs a warning and returns 0 for an unknown token name.
         */
        [[nodiscard]] int metric(const QString& tokenName) const;

        void applyAppearance(const QString& themeName,
                             const QString& fontFamily, int fontSizePoints);

        /**
         * @brief Defines the Client Token \p name with one value per Color
         * Scheme.
         *
         * Every Theme resolves the token by its Color Scheme (the System
         * Theme by the OS preference) unless it overrides it in
         * Theme::clientColors; color() returns the active value. Re-applies
         * the active Theme and emits appearanceChanged(). A name that is
         * already an aIDE Design Token or a defined Client Token logs a
         * warning and is ignored.
         */
        void defineToken(const QString& name, const QColor& lightValue,
                         const QColor& darkValue);

        /**
         * @brief Appends the client QSS \p qss after aIDE's style sheet, for
         * every Theme, so client rules win at equal specificity.
         *
         * `${token-name}` placeholders resolve against the active Theme's
         * aIDE Design Tokens and Client Tokens and re-resolve on every Theme
         * switch. An unknown placeholder logs a warning and is left as it
         * is. Style sheets apply in registration order. Re-applies the
         * active Theme and emits appearanceChanged().
         */
        void addStyleSheet(const QString& qss);

    signals:
        void colorSchemeChanged(aide::ColorScheme scheme);
        void appearanceChanged();

    private:
        void applyTheme(const Theme& theme);

        // Register without applying; false (after a warning) when rejected.
        bool addTheme(Theme theme);
        bool addClientToken(const ClientTokenDefinition& token);

        static void applyIconSettings(const Theme& theme, ColorScheme scheme);

        // Logs a warning through the injected logger, prefixed with
        // "AppearanceManager: "; a no-op without a logger.
        template <typename... Args>
        void warn(const std::format_string<Args...> fmt, Args&&... args) const
        {
            if (m_logger) {
                m_logger->warn("AppearanceManager: {}",
                               std::format(fmt, std::forward<Args>(args)...));
            }
        }

        // nullptr for an unknown Theme name.
        Theme* findTheme(const QString& name);
        void restoreFromSettings();
        void honorPersistedThemeIfPending(const QString& themeName);
        void reapplySystemTheme();

        std::shared_ptr<SettingsInterface> m_settings;
        LoggerPtr m_logger;
        std::vector<Theme> m_themes;
        QString m_activeThemeName;
        QFont m_activeFont;
        ColorScheme m_activeScheme{ColorScheme::Light};
        ColorTokenSet<QColor> m_activeColors;
        MetricTokenSet<int> m_activeMetrics;

        std::vector<ClientTokenDefinition> m_clientTokens;
        QHash<QString, QColor> m_activeClientColors;
        QStringList m_clientStyleSheets;

        void updateSystemThemeConnection();

    private slots:
        void onOsColorSchemeChanged();
    };
} // namespace aide

#endif // AIDE_APPEARANCE_MANAGER_HPP
