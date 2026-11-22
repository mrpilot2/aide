#ifndef AIDE_STYLESHEET_HPP
#define AIDE_STYLESHEET_HPP

#include <QHash>
#include <QString>

#include "designtokens.hpp"

namespace aide::design
{
    /**
     * @brief Replaces every `${name}` in \p qss with \p values[name].
     *
     * Placeholders are matched by their full name, so names sharing a prefix
     * (`text` / `text-muted`) never collide. Unknown placeholders are left
     * as they are.
     */
    QString resolvePlaceholders(const QString& qss,
                                const QHash<QString, QString>& values);

    /**
     * @brief Application-wide Qt style sheet implementing the design system
     * (flat surfaces, hairline borders, visible focus, data font for numbers).
     *
     * Loads aIDE's QSS resource (`:/aide/style/aide.qss`) and resolves its
     * `${token-name}` placeholders from the effective colour tokens \p colors
     * and the effective metric tokens \p metrics.
     */
    QString applicationStyleSheet(const ColorTokens& colors,
                                  const Metrics& metrics);
} // namespace aide::design

#endif // AIDE_STYLESHEET_HPP
