#ifndef AIDE_APPEARANCE_CONTRIBUTIONS_INTERFACE_HPP
#define AIDE_APPEARANCE_CONTRIBUTIONS_INTERFACE_HPP

#include <QColor>
#include <QString>
#include <QStringList>

#include <aide/colorscheme.hpp>
#include <aide/stylesheethandle.hpp>
#include <aide/theme.hpp>

namespace aide
{
    /**
     * @brief Adds Themes, Client Tokens and style sheets, and reads the active
     * appearance: the part of the AppearanceManager that is open to Plugins
     * too.
     *
     * Choosing the active Theme and the font is left to the client and the
     * user.
     */
    class AppearanceContributionsInterface
    {
    public:
        virtual ~AppearanceContributionsInterface() = default;

        /**
         * @brief Registers @p theme and applies it if it is the user's saved
         * choice.
         *
         * @return false, registering nothing, when a Theme with that name is
         *         already registered: the first registration keeps the name.
         */
        virtual bool registerTheme(Theme theme) = 0;

        /**
         * @brief Removes the Theme @p name. If it is active, the System Theme
         * is applied instead; the user's saved choice is kept, so the Theme
         * is applied again when it is registered again.
         *
         * @return false for a built-in or unknown Theme.
         */
        virtual bool removeTheme(const QString& name) = 0;

        /**
         * @brief Defines the Client Token @p name with one value per Color
         * Scheme.
         *
         * @return false, defining nothing, when @p name is an aIDE Design
         *         Token or a Client Token already: the first definition keeps
         *         the name.
         */
        virtual bool defineToken(const QString& name, const QColor& lightValue,
                                 const QColor& darkValue) = 0;

        /// Removes the Client Token @p name; false if there is none.
        virtual bool removeToken(const QString& name) = 0;

        /**
         * @brief Appends the QSS @p qss after aIDE's style sheet, for every
         * Theme. `${token-name}` placeholders resolve against the active
         * Theme's tokens.
         *
         * @return a handle for removeStyleSheet().
         */
        virtual StyleSheetHandle addStyleSheet(const QString& qss) = 0;

        /// Removes the style sheet that addStyleSheet() returned @p handle
        /// for; false if there is none.
        virtual bool removeStyleSheet(StyleSheetHandle handle) = 0;

        [[nodiscard]] virtual QStringList themeNames() const = 0;

        // cppcheck-suppress returnByReference
        [[nodiscard]] virtual QString activeThemeName() const = 0;

        [[nodiscard]] virtual ColorScheme colorScheme() const = 0;

        /// The active value of a colour Design Token or Client Token; an
        /// invalid QColor for an unknown name.
        [[nodiscard]] virtual QColor color(const QString& tokenName) const = 0;

        /// The active value, in pixels, of a metric Design Token; 0 for an
        /// unknown name.
        [[nodiscard]] virtual int metric(const QString& tokenName) const = 0;
    };
} // namespace aide

#endif // AIDE_APPEARANCE_CONTRIBUTIONS_INTERFACE_HPP
