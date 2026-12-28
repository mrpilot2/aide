#ifndef AIDE_PLUGIN_APPEARANCE_HPP
#define AIDE_PLUGIN_APPEARANCE_HPP

#include <vector>

#include <QString>
#include <QStringList>

#include <aide/appearancecontributionsinterface.hpp>

namespace aide
{
    class AppearanceManager;
} // namespace aide

namespace aide::core
{
    class ContributionGate;

    /**
     * @brief Passes a Plugin's Themes, Client Tokens and style sheets on to
     * the AppearanceManager, and remembers them to remove them again.
     *
     * The Plugin removes only what it added.
     */
    class PluginAppearance : public AppearanceContributionsInterface
    {
    public:
        /// @param gate and @p manager must outlive this object.
        PluginAppearance(const ContributionGate& gate,
                         AppearanceManager& manager);

        /// Removes what the Plugin added and applies the appearance once.
        /// Close the gate before.
        void removeAll();

        bool registerTheme(Theme theme) override;

        bool removeTheme(const QString& name) override;

        bool defineToken(const QString& name, const QColor& lightValue,
                         const QColor& darkValue) override;

        bool removeToken(const QString& name) override;

        StyleSheetHandle addStyleSheet(const QString& qss) override;

        bool removeStyleSheet(StyleSheetHandle handle) override;

        [[nodiscard]] QStringList themeNames() const override;

        // cppcheck-suppress returnByReference
        [[nodiscard]] QString activeThemeName() const override;

        [[nodiscard]] ColorScheme colorScheme() const override;

        [[nodiscard]] QColor color(const QString& tokenName) const override;

        [[nodiscard]] int metric(const QString& tokenName) const override;

    private:
        const ContributionGate& m_gate;
        AppearanceManager& m_manager;
        QStringList m_themes;
        QStringList m_tokens;
        std::vector<StyleSheetHandle> m_styleSheets;
    };
} // namespace aide::core

#endif // AIDE_PLUGIN_APPEARANCE_HPP
