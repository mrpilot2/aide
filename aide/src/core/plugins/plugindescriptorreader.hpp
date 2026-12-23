#ifndef AIDE_PLUGIN_DESCRIPTOR_READER_HPP
#define AIDE_PLUGIN_DESCRIPTOR_READER_HPP

#include <optional>

#include <QJsonObject>
#include <QString>

#include <aide/plugindescriptor.hpp>

namespace aide::core
{
    struct PluginDescriptorResult
    {
        /// Empty if a required field is missing or malformed.
        std::optional<PluginDescriptor> descriptor;
        /// Then names that field.
        QString error;
    };

    /**
     * @brief Reads the Plugin Descriptor from the JSON that aide_add_plugin()
     * embeds in a plugin library: the author's plugin.json under the key
     * "descriptor".
     */
    [[nodiscard]] PluginDescriptorResult readPluginDescriptor(
        const QJsonObject& metadata);
} // namespace aide::core

#endif // AIDE_PLUGIN_DESCRIPTOR_READER_HPP
