#ifndef AIDE_PLUGIN_CONTEXT_HPP
#define AIDE_PLUGIN_CONTEXT_HPP

#include <aide/plugindescriptor.hpp>

namespace aide
{
    /**
     * @brief What a Plugin is given when it starts.
     *
     * Valid from the call of PluginInterface::start() until
     * PluginInterface::stop() returns.
     */
    class PluginContext
    {
    public:
        virtual ~PluginContext() = default;

        /// The Plugin's own descriptor.
        [[nodiscard]] virtual const PluginDescriptor& descriptor() const = 0;
    };
} // namespace aide

#endif // AIDE_PLUGIN_CONTEXT_HPP
