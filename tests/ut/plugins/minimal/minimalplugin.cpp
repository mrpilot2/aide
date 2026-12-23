#include "minimalplugin.hpp"

#include <aide/plugincontext.hpp>

#include "pluginevents.hpp"

using aide::PluginStartResult;
using aide::test::MinimalPlugin;

PluginStartResult MinimalPlugin::start(PluginContext& context)
{
    recordPluginEvent("start " + context.descriptor().name().toUtf8());
    return PluginStartResult::success();
}

void MinimalPlugin::stop()
{
    recordPluginEvent("stop Minimal");
}
