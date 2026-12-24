#include "outoftreeplugin.hpp"

#include <aide/plugincontext.hpp>
#include <aidetest/greeting.hpp>

aide::PluginStartResult OutOfTreePlugin::start(aide::PluginContext& context)
{
    const auto greeting = aidetest::greeting(context.descriptor().name());
    if (m_service != nullptr) { m_service->greet(greeting); }
    return aide::PluginStartResult::success();
}

void OutOfTreePlugin::stop() {}
