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
#include <aide/appearancecontributionsinterface.hpp>
#include <aide/appearanceregistrations.hpp>
#include <aide/colorscheme.hpp>
#include <aide/loggerinterface.hpp>
#include <aide/notificationtype.hpp>
#include <aide/stylesheethandle.hpp>
#include <aide/theme.hpp>
#include <aide/themetokens.hpp>

namespace aide
{
    class SettingsInterface;

    class AIDECORE_EXPORT AppearanceManager
        : public QObject
        , public AppearanceContributionsInterface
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

        /**
         * @brief Registers \p theme and applies it if it is the user's saved
         * choice.
         *
         * A name that is already registered logs a warning and is ignored.
         * Inside an AppearanceBatch the saved Theme becomes active at once
         * and is applied at the end of the batch.
         *
         * @return whether the Theme was registered.
         */
        bool registerTheme(Theme theme) override;

        /**
         * @brief Removes the client Theme \p name.
         *
         * If it is active, the System Theme is applied instead. The user's
         * saved choice is kept, so the Theme is applied again when it is
         * registered again, unless the user picked another one meanwhile.
         *
         * Logs a warning and returns false for a built-in or unknown Theme.
         */
        bool removeTheme(const QString& name) override;

        void addIconSearchPath(const QString& themeName,
                               const QString& searchPath);

        [[nodiscard]] QStringList themeNames() const override;
        // cppcheck-suppress returnByReference
        [[nodiscard]] QString activeThemeName() const override;
        [[nodiscard]] QFont activeFont() const;
        [[nodiscard]] ColorScheme colorScheme() const override;
        [[nodiscard]] QColor severityColor(NotificationType type) const;

        /**
         * @brief The active Theme's value of the colour Design Token
         * \p tokenName (kebab-case, e.g. `"accent"`, `"severity-error"`).
         *
         * Logs a warning and returns an invalid QColor for an unknown
         * token name.
         */
        [[nodiscard]] QColor color(const QString& tokenName) const override;

        /**
         * @brief The active Theme's value, in pixels, of the metric Design
         * Token \p tokenName (e.g. `"radius-control"`, `"space-md"`).
         *
         * Logs a warning and returns 0 for an unknown token name.
         */
        [[nodiscard]] int metric(const QString& tokenName) const override;

        /**
         * @brief Applies the Theme \p themeName and the font, and saves them
         * as the user's choice.
         */
        void applyAppearance(const QString& themeName,
                             const QString& fontFamily, int fontSizePoints);

        /**
         * @brief Applies and saves the font only.
         *
         * Unlike applyAppearance(), this doesn't pick a Theme: a saved Theme
         * that is not registered at the moment stays the user's choice.
         */
        void applyFont(const QString& fontFamily, int fontSizePoints);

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
         *
         * @return whether the token was defined.
         */
        bool defineToken(const QString& name, const QColor& lightValue,
                         const QColor& darkValue) override;

        /**
         * @brief Removes the Client Token \p name, re-applies the active Theme
         * and emits appearanceChanged().
         *
         * Remove style sheets that use the token too, within one
         * AppearanceBatch; otherwise their placeholders become unknown. Logs
         * a warning and returns false for an aIDE Design Token or an unknown
         * name.
         */
        bool removeToken(const QString& name) override;

        /**
         * @brief Appends the client QSS \p qss after aIDE's style sheet, for
         * every Theme, so client rules win at equal specificity.
         *
         * `${token-name}` placeholders resolve against the active Theme's
         * aIDE Design Tokens and Client Tokens and re-resolve on every Theme
         * switch. An unknown placeholder logs a warning and is left as it
         * is. Style sheets apply in registration order. Re-applies the
         * active Theme and emits appearanceChanged().
         *
         * @return a handle for removeStyleSheet(); ignore it for a style sheet
         * that stays.
         */
        StyleSheetHandle addStyleSheet(const QString& qss) override;

        /**
         * @brief Removes the style sheet that addStyleSheet() returned
         * \p handle for, re-applies the active Theme and emits
         * appearanceChanged().
         *
         * Logs a warning and returns false if there is no such style sheet.
         */
        bool removeStyleSheet(StyleSheetHandle handle) override;

    signals:
        void colorSchemeChanged(aide::ColorScheme scheme);
        void appearanceChanged();

        /** @brief A Theme was registered or removed; see themeNames(). */
        void themesChanged();

    private:
        friend class AppearanceBatch;

        struct ClientStyleSheet
        {
            StyleSheetHandle handle;
            QString qss;
        };

        void beginBatch();
        void endBatch();

        // Applies the active Theme, or leaves that to the end of the batch.
        void refreshAppearance();
        void applyActiveTheme();
        void applyTheme(const Theme& theme);

        // Register without applying; false (after a warning) when rejected.
        bool addTheme(Theme theme);
        bool addClientToken(const ClientTokenDefinition& token);
        StyleSheetHandle appendStyleSheet(const QString& qss);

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
        [[nodiscard]] QString savedThemeName() const;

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
        std::vector<ClientStyleSheet> m_clientStyleSheets;
        quint64 m_nextStyleSheetHandle{1};

        int m_batchDepth{0};
        bool m_refreshPending{false};

        void updateSystemThemeConnection();

    private slots:
        void onOsColorSchemeChanged();
    };
} // namespace aide

#endif // AIDE_APPEARANCE_MANAGER_HPP
