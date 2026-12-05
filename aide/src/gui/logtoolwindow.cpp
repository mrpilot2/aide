#include "logtoolwindow.hpp"

#include <QCoreApplication>

#include <aide/logger/loggerfactory.hpp>

#include "logview.hpp"

bool aide::gui::enableLogToolWindow(ToolWindowManagerInterface& toolWindows,
                                    const BuiltInToolWindowOptions& options)
{
    const auto descriptor = options.applyTo(
        ToolWindowDescriptor{
            logToolWindowId(),
            QCoreApplication::translate("aide::gui::LogToolWindow", "Log")}
            .setDefaultPlace(ToolWindowAnchor::Bottom, ToolWindowSplit::Primary)
            .setHelpTopic(logToolWindowHelpTopic()));

    return toolWindows.registerToolWindow(descriptor, []() -> QWidget* {
        return new LogView(core::LoggerFactory::logSink());
    });
}
