#include "helpedplugin.hpp"

#include <aide/helptopicid.hpp>
#include <aide/plugincontext.hpp>

using aide::PluginStartResult;
using aide::test::HelpedPlugin;

PluginStartResult HelpedPlugin::start(PluginContext& context)
{
    if (!context.declareHelpTopic(HelpTopicId{"test.helped/import"})) {
        return PluginStartResult::failure("Could not declare the Help Topic");
    }
    return PluginStartResult::success();
}

void HelpedPlugin::stop() {}
