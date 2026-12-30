#include "crashingplugin.hpp"

#include <cstdlib>

#include <QtGlobal>

using aide::PluginStartResult;
using aide::test::CrashingPlugin;

namespace
{
    // What the host process ends with, so that the test sees the crash.
    constexpr int crashExitCode{86};
} // namespace

PluginStartResult CrashingPlugin::start(PluginContext& /*context*/)
{
    if (qEnvironmentVariable("AIDE_TEST_CRASH") == QLatin1String{"1"}) {
        // Without unwinding or cleaning up, like a crash.
        std::_Exit(crashExitCode);
    }
    return PluginStartResult::success();
}

void CrashingPlugin::stop() {}
