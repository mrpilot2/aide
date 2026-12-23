#ifndef AIDE_STYLESHEET_HPP
#define AIDE_STYLESHEET_HPP

#include <QColor>
#include <QHash>
#include <QString>
#include <QStringList>

#include "designtokens.hpp"

namespace aide::design
{
    /**
     * @brief Replaces every `${name}` in \p qss with \p values[name].
     *
     * Placeholders are matched by their full name, so names sharing a prefix
     * (`text` / `text-muted`) never collide. Unknown placeholders are left
     * as they are; their names are appended to \p unknownNames when given.
     */
    QString resolvePlaceholders(const QString& qss,
                                const QHash<QString, QString>& values,
                                QStringList* unknownNames = nullptr);

    struct StyleSheet
    {
        QString text;
        // Placeholder names that matched no token, in order of appearance.
        QStringList unknownPlaceholders;
    };

    /**
     * @brief Application-wide Qt style sheet implementing the design system
     * (flat surfaces, hairline borders, visible focus, data font for numbers).
     *
     * Loads aIDE's QSS resource (`:/aide/style/aide.qss`) and resolves its
     * `${token-name}` placeholders from the effective colour tokens \p colors
     * and the effective metric tokens \p metrics, then appends the client
     * style sheets \p clientStyleSheets in order, resolved against the same
     * tokens plus the effective Client Tokens \p clientColors.
     */
    StyleSheet applicationStyleSheet(const ColorTokens& colors,
                                     const Metrics& metrics,
                                     const QHash<QString, QColor>& clientColors,
                                     const QStringList& clientStyleSheets);
} // namespace aide::design

#endif // AIDE_STYLESHEET_HPP
