#ifndef AIDE_LOG_TOOL_WINDOW_HPP
#define AIDE_LOG_TOOL_WINDOW_HPP

#include <aide/builtintoolwindows.hpp>
#include <aide/toolwindowmanagerinterface.hpp>

namespace aide::gui
{
    /**
     * @brief Registers the built-in Log Tool Window with @p toolWindows; see
     * Application::enableLogToolWindow().
     */
    bool enableLogToolWindow(ToolWindowManagerInterface& toolWindows,
                             const BuiltInToolWindowOptions& options);
} // namespace aide::gui

#endif // AIDE_LOG_TOOL_WINDOW_HPP
