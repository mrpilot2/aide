#ifndef AIDE_PRIVATE_LIBRARY_PLUGIN_HPP
#define AIDE_PRIVATE_LIBRARY_PLUGIN_HPP

#include <aide/plugininterface.hpp>

namespace aide::test
{
    class PrivateLibraryPlugin : public PluginInterface
    {
    public:
        PluginStartResult start(PluginContext& context) override;

        void stop() override;
    };
} // namespace aide::test

#endif // AIDE_PRIVATE_LIBRARY_PLUGIN_HPP
