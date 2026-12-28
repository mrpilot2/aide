#include "privatelibraryplugin.hpp"

#include "pluginevents.hpp"
#include "privatelibrary.hpp"

using aide::PluginStartResult;
using aide::test::PrivateLibraryPlugin;

PluginStartResult PrivateLibraryPlugin::start(
    [[maybe_unused]] PluginContext& context)
{
    recordPluginEvent("start with " + privateLibraryName());
    return PluginStartResult::success();
}

void PrivateLibraryPlugin::stop() {}
