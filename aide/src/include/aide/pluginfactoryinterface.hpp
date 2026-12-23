#ifndef AIDE_PLUGIN_FACTORY_INTERFACE_HPP
#define AIDE_PLUGIN_FACTORY_INTERFACE_HPP

#include <QtPlugin>

#include <aide/plugininterface.hpp>

namespace aide
{
    /**
     * @brief The entry point of a plugin library. aide_add_plugin() generates
     * the class that implements it; Plugin authors don't use it.
     */
    class PluginFactoryInterface
    {
    public:
        virtual ~PluginFactoryInterface() = default;

        [[nodiscard]] virtual PluginPtr create() const = 0;
    };
} // namespace aide

// aIDE recognises plugin libraries by this text, also those built with another
// aIDE release: never change it. cmake/pluginfactory.cpp.in repeats it.
Q_DECLARE_INTERFACE(aide::PluginFactoryInterface, "aide.PluginFactoryInterface")

#endif // AIDE_PLUGIN_FACTORY_INTERFACE_HPP
