#ifndef AIDE_HELPED_PLUGIN_HPP
#define AIDE_HELPED_PLUGIN_HPP

#include <aide/plugininterface.hpp>

namespace aide::test
{
    /// Has its own help site and declares the Help Topic test.helped/import.
    class HelpedPlugin : public PluginInterface
    {
    public:
        PluginStartResult start(PluginContext& context) override;

        void stop() override;
    };
} // namespace aide::test

#endif // AIDE_HELPED_PLUGIN_HPP
