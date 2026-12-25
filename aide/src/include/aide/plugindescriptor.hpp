#ifndef AIDE_PLUGIN_DESCRIPTOR_HPP
#define AIDE_PLUGIN_DESCRIPTOR_HPP

#include <memory>

#include <QString>
#include <QUrl>
#include <QVersionNumber>

#include <aide/aidecore_export.h>
#include <aide/pluginid.hpp>

namespace aide
{
    /**
     * @brief What a Plugin declares about itself in its plugin.json;
     * readable without running the Plugin.
     *
     * A read-only value; copies share their data.
     */
    class AIDECORE_EXPORT PluginDescriptor
    {
    public:
        /// What a Plugin may leave out; empty if it does.
        struct OptionalFields
        {
            QString description;
            QString group;
            QUrl projectUrl;
            QUrl docsUrl;
            QString copyright;
            QString license;
        };

        PluginDescriptor(PluginId id, QString name, QVersionNumber version,
                         QString vendor, OptionalFields optional = {});

        [[nodiscard]] const PluginId& id() const;

        /// In the application's language, if the Plugin has a translation.
        [[nodiscard]] const QString& name() const;

        /// Always major.minor.patch.
        [[nodiscard]] const QVersionNumber& version() const;

        [[nodiscard]] const QString& vendor() const;

        /// In the application's language, if the Plugin has a translation.
        [[nodiscard]] const QString& description() const;

        /// The Plugin Group, in English.
        [[nodiscard]] const QString& group() const;

        /// An http or https URL.
        [[nodiscard]] const QUrl& projectUrl() const;

        /// An http or https URL; not the Plugin's Help Base URL.
        [[nodiscard]] const QUrl& docsUrl() const;

        [[nodiscard]] const QString& copyright() const;

        /// Preferably an SPDX identifier.
        [[nodiscard]] const QString& license() const;

    private:
        struct Data;
        std::shared_ptr<const Data> m_data;
    };
} // namespace aide

#endif // AIDE_PLUGIN_DESCRIPTOR_HPP
