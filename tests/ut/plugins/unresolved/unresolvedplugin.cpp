#include "unresolvedplugin.hpp"

using aide::PluginStartResult;
using aide::test::UnresolvedPlugin;

namespace aide::test
{
    void definedNowhere();
} // namespace aide::test

PluginStartResult UnresolvedPlugin::start(PluginContext& /*context*/)
{
    definedNowhere();
    return PluginStartResult::success();
}

void UnresolvedPlugin::stop() {}
