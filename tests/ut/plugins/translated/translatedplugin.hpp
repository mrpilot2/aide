#ifndef AIDE_TRANSLATED_PLUGIN_HPP
#define AIDE_TRANSLATED_PLUGIN_HPP

#include <aide/plugininterface.hpp>

namespace aide::test
{
    /// Records "start <text>" and "stop <text>" with a text it translates.
    class TranslatedPlugin : public PluginInterface
    {
    public:
        PluginStartResult start(PluginContext& context) override;

        void stop() override;
    };
} // namespace aide::test

#endif // AIDE_TRANSLATED_PLUGIN_HPP
