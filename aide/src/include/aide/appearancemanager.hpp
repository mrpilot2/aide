#ifndef AIDE_APPEARANCE_MANAGER_HPP
#define AIDE_APPEARANCE_MANAGER_HPP

#include <memory>
#include <vector>

#include <QColor>
#include <QFont>
#include <QObject>
#include <QStringList>

#include <aide/colorscheme.hpp>
#include <aide/notificationtype.hpp>
#include <aide/theme.hpp>
#include <aide/themetokens.hpp>

namespace aide
{
    class SettingsInterface;

    class AppearanceManager : public QObject
    {
        Q_OBJECT

    public:
        explicit AppearanceManager(std::shared_ptr<SettingsInterface> settings,
                                   QObject* parent = nullptr);

        void registerTheme(Theme theme);
        void addIconSearchPath(const QString& themeName,
                               const QString& searchPath);

        [[nodiscard]] QStringList themeNames() const;
        [[nodiscard]] QString activeThemeName() const;
        [[nodiscard]] QFont activeFont() const;
        [[nodiscard]] ColorScheme colorScheme() const;
        [[nodiscard]] QColor severityColor(NotificationType type) const;

        /**
         * @brief The active Theme's value of the colour Design Token
         * \p tokenName (kebab-case, e.g. `"accent"`, `"severity-error"`).
         *
         * Returns an invalid QColor for an unknown token name.
         */
        [[nodiscard]] QColor color(const QString& tokenName) const;

        /**
         * @brief The active Theme's value, in pixels, of the metric Design
         * Token \p tokenName (e.g. `"radius-control"`, `"space-md"`).
         *
         * Returns 0 for an unknown token name.
         */
        [[nodiscard]] int metric(const QString& tokenName) const;

        void applyAppearance(const QString& themeName,
                             const QString& fontFamily, int fontSizePoints);

    signals:
        void colorSchemeChanged(aide::ColorScheme scheme);
        void appearanceChanged();

    private:
        void applyTheme(const Theme& theme);

        static void applyIconSettings(const Theme& theme, ColorScheme scheme);

        Theme& findTheme(const QString& name);
        [[nodiscard]] const Theme& findTheme(const QString& name) const;
        void restoreFromSettings();
        void honorPersistedThemeIfPending(const QString& themeName);
        void reapplySystemTheme();

        std::shared_ptr<SettingsInterface> m_settings;
        std::vector<Theme> m_themes;
        QString m_activeThemeName;
        QFont m_activeFont;
        ColorScheme m_activeScheme{ColorScheme::Light};
        ColorTokenSet<QColor> m_activeColors;
        MetricTokenSet<int> m_activeMetrics;

        void updateSystemThemeConnection();

    private slots:
        void onOsColorSchemeChanged();
    };
} // namespace aide

#endif // AIDE_APPEARANCE_MANAGER_HPP
