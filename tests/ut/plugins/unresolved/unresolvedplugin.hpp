#ifndef AIDE_UNRESOLVED_PLUGIN_HPP
#define AIDE_UNRESOLVED_PLUGIN_HPP

#include <aide/plugininterface.hpp>

namespace aide::test
{
    // Calls a function that no library defines.
    class UnresolvedPlugin : public PluginInterface
    {
    public:
        PluginStartResult start(PluginContext& context) override;

        void stop() override;
    };
} // namespace aide::test

#endif // AIDE_UNRESOLVED_PLUGIN_HPP
