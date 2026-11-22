#ifndef AIDE_APPEARANCE_REGISTRATIONS_HPP
#define AIDE_APPEARANCE_REGISTRATIONS_HPP

#include <vector>

#include <QColor>
#include <QString>
#include <QStringList>

#include <aide/theme.hpp>

namespace aide
{
    /**
     * @brief A Client Token: a client colour with one value per Color Scheme.
     */
    struct ClientTokenDefinition
    {
        QString name;
        QColor light;
        QColor dark;
    };

    /**
     * @brief Client Tokens, client QSS and Themes a client registers before
     * the AppearanceManager first applies a Theme.
     *
     * Filled through ApplicationConfig::defineToken(), addStyleSheet() and
     * registerTheme(). Each list keeps registration order.
     */
    struct AppearanceRegistrations
    {
        std::vector<ClientTokenDefinition> clientTokens;
        QStringList styleSheets;
        std::vector<Theme> themes;
    };
} // namespace aide

#endif // AIDE_APPEARANCE_REGISTRATIONS_HPP
