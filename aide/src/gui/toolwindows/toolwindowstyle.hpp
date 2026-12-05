#ifndef AIDE_TOOL_WINDOW_STYLE_HPP
#define AIDE_TOOL_WINDOW_STYLE_HPP

#include <QString>

namespace aide::gui
{
    /**
     * @brief aIDE's additions to the style of Tool Window title bars.
     *
     * The options button ("⋮") and client title actions with a menu open
     * their menu on a click, like the More Tool Windows button; they draw no
     * menu indicator arrow. Applies to the dock manager's widgets and to a
     * floating window's.
     */
    inline QString toolWindowTitleBarStyleSheet()
    {
        return QStringLiteral(
            "\nads--CDockAreaTitleBar QToolButton::menu-indicator "
            "{ image: none; width: 0px; }\n");
    }
} // namespace aide::gui

#endif // AIDE_TOOL_WINDOW_STYLE_HPP
