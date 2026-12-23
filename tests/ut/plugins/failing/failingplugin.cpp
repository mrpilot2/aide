#include "failingplugin.hpp"

#include "pluginevents.hpp"

using aide::PluginStartResult;
using aide::test::FailingPlugin;

PluginStartResult FailingPlugin::start(PluginContext& /*context*/)
{
    recordPluginEvent("start Failing");
    return PluginStartResult::failure("This plugin always fails");
}

void FailingPlugin::stop()
{
    recordPluginEvent("stop Failing");
}
