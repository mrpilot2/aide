#ifndef AIDE_FAILING_PLUGIN_HPP
#define AIDE_FAILING_PLUGIN_HPP

#include <aide/plugininterface.hpp>

namespace aide::test
{
    class FailingPlugin : public PluginInterface
    {
    public:
        PluginStartResult start(PluginContext& context) override;

        void stop() override;
    };
} // namespace aide::test

#endif // AIDE_FAILING_PLUGIN_HPP
