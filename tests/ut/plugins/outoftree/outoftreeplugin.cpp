#include "outoftreeplugin.hpp"

#include <aide/plugincontext.hpp>
#include <aide/servicesinterface.hpp>
#include <aidetest/greeting.hpp>

aide::PluginStartResult OutOfTreePlugin::start(aide::PluginContext& context)
{
    m_service           = context.services().find<aidetest::GreetingService>();
    const auto greeting = aidetest::greeting(context.descriptor().name());
    if (m_service != nullptr) { m_service->greet(greeting); }
    return aide::PluginStartResult::success();
}

void OutOfTreePlugin::stop() {}
