#ifndef AIDE_CRASHING_PLUGIN_HPP
#define AIDE_CRASHING_PLUGIN_HPP

#include <aide/plugininterface.hpp>

namespace aide::test
{
    /// Ends the process in start() when the environment variable
    /// AIDE_TEST_CRASH is 1, as a crash would; runs otherwise.
    class CrashingPlugin : public PluginInterface
    {
    public:
        PluginStartResult start(PluginContext& context) override;

        void stop() override;
    };
} // namespace aide::test

#endif // AIDE_CRASHING_PLUGIN_HPP
