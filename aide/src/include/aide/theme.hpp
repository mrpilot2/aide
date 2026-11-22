#ifndef AIDE_THEME_HPP
#define AIDE_THEME_HPP

#include <QColor>
#include <QHash>
#include <QString>
#include <QStringList>

#include <aide/colorscheme.hpp>
#include <aide/themetokens.hpp>

namespace aide
{
    /**
     * @brief A named look: a declared Color Scheme, the colour Design Tokens
     * that differ from that scheme's built-in set, and an icon theme.
     */
    struct Theme
    {
        QString name;
        /// Selects the fallback tokens and the icon set, and is what
        /// AppearanceManager::colorScheme() reports while the Theme is active.
        ColorScheme colorScheme{ColorScheme::Light};
        /// Colour token overrides; unset tokens use the Color Scheme's values.
        ThemeColors colors{};
        /// Client Token overrides by token name; Client Tokens not listed
        /// use the value defined for colorScheme.
        // The initializer lets designated initializers omit the member.
        // NOLINTNEXTLINE(readability-redundant-member-init)
        QHash<QString, QColor> clientColors{};
        /// Metric token overrides; unset tokens use the shared defaults.
        ThemeMetrics metrics{};
        /// Icon theme to activate. Empty selects aIDE's bundled icon set
        /// matching colorScheme.
        QString iconThemeName;
        QStringList iconSearchPaths;
    };
} // namespace aide

#endif // AIDE_THEME_HPP
