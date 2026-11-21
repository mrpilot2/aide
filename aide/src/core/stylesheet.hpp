#ifndef AIDE_STYLESHEET_HPP
#define AIDE_STYLESHEET_HPP

#include <QPalette>
#include <QString>

namespace aide::design
{
    /**
     * @brief Application-wide Qt style sheet implementing the design system
     * (flat surfaces, hairline borders, visible focus, data font for numbers).
     *
     * Every colour is derived from \p palette so custom consumer themes get
     * the same structure with their own colours.
     */
    QString applicationStyleSheet(const QPalette& palette);
} // namespace aide::design

#endif // AIDE_STYLESHEET_HPP
