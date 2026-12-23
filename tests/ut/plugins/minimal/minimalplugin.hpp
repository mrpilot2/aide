#ifndef AIDE_MINIMAL_PLUGIN_HPP
#define AIDE_MINIMAL_PLUGIN_HPP

#include <aide/plugininterface.hpp>

namespace aide::test
{
    class MinimalPlugin : public PluginInterface
    {
    public:
        PluginStartResult start(PluginContext& context) override;

        void stop() override;
    };
} // namespace aide::test

#endif // AIDE_MINIMAL_PLUGIN_HPP
