#ifndef AIDE_QT_PLUGIN_LOADER_HPP
#define AIDE_QT_PLUGIN_LOADER_HPP

#include <vector>

#include <QString>

#include "pluginloader.hpp"

namespace aide::core
{
    /// The PluginLoader for real libraries, built with aide_add_plugin().
    class QtPluginLoader : public PluginLoader
    {
    public:
        [[nodiscard]] std::vector<PluginLibrary> findLibraries(
            const QString& installLocation) const override;

        /// The library stays loaded until the process exits (ADR 0006).
        [[nodiscard]] PluginLoadResult load(
            const QString& libraryPath) override;
    };
} // namespace aide::core

#endif // AIDE_QT_PLUGIN_LOADER_HPP
