#ifndef AIDE_NO_PLUGINS_HPP
#define AIDE_NO_PLUGINS_HPP

#include <optional>
#include <vector>

#include <aide/pluginlistinterface.hpp>

namespace aide::core
{
    /// The empty list of an application without Feature::Plugins.
    class NoPlugins : public PluginListInterface
    {
    public:
        [[nodiscard]] std::vector<PluginRecord> plugins() const override
        {
            return {};
        }

        [[nodiscard]] std::optional<PluginRecord> plugin(
            [[maybe_unused]] const PluginId& id) const override
        {
            return std::nullopt;
        }
    };
} // namespace aide::core

#endif // AIDE_NO_PLUGINS_HPP
