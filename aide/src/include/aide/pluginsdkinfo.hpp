#ifndef AIDE_PLUGIN_SDK_INFO_HPP
#define AIDE_PLUGIN_SDK_INFO_HPP

#include <QString>

namespace aide
{
    /**
     * @brief What a Plugin must have been built for to run in a client
     * application. aide_add_plugin_sdk() generates a function that returns it,
     * for ApplicationConfig::setPluginSdk(); don't write the values by hand.
     */
    struct PluginSdkInfo
    {
        /// Identifies the client application, e.g. "com.example.myapplication".
        QString applicationId;
        /// The version of what the client offers to Plugins; compared as a
        /// text.
        QString pluginApiVersion;
    };
} // namespace aide

#endif // AIDE_PLUGIN_SDK_INFO_HPP
