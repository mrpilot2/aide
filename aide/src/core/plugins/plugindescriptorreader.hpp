#ifndef AIDE_PLUGIN_DESCRIPTOR_READER_HPP
#define AIDE_PLUGIN_DESCRIPTOR_READER_HPP

#include <vector>

#include <QJsonObject>
#include <QLocale>
#include <QString>
#include <QStringList>

#include <aide/plugindescriptor.hpp>

namespace aide::core
{
    /// The descriptor format this aIDE knows; aide_add_plugin() writes it.
    inline constexpr int PLUGIN_DESCRIPTOR_FORMAT{1};

    /// Why a Plugin is Invalid.
    struct InvalidReason
    {
        /// For the user.
        QString reason;
        QString logText;
    };

    struct PluginDescriptorResult
    {
        /// Fields that are missing or malformed are empty.
        PluginDescriptor descriptor;
        /// If greater than PLUGIN_DESCRIPTOR_FORMAT, only the required fields
        /// were read; they are the same in every format.
        int format{0};
        /// The required fields that are missing or malformed. None for a newer
        /// format, whose rules may differ.
        std::vector<InvalidReason> errors;
        /// The malformed optional fields, for the log.
        QStringList warnings;
        /// The names of the fields this aIDE doesn't know.
        QStringList unknownFields;
    };

    /// Whether @p text has the syntax of a Plugin ID; the reserved prefix
    /// "aide." is not checked.
    [[nodiscard]] bool isPluginId(const QString& text);

    /**
     * @brief Reads the Plugin Descriptor from the JSON that aide_add_plugin()
     * embeds in a plugin library: the author's plugin.json under the key
     * "descriptor" and the number of its format under "format".
     *
     * aide_add_plugin() checks the same rules, so change them there too.
     *
     * @param locale the application's language, for the translated fields.
     */
    [[nodiscard]] PluginDescriptorResult readPluginDescriptor(
        const QJsonObject& metadata, const QLocale& locale = QLocale{});
} // namespace aide::core

#endif // AIDE_PLUGIN_DESCRIPTOR_READER_HPP
