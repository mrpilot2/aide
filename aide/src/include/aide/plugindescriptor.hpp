#ifndef AIDE_PLUGIN_DESCRIPTOR_HPP
#define AIDE_PLUGIN_DESCRIPTOR_HPP

#include <memory>
#include <vector>

#include <QString>
#include <QUrl>
#include <QVersionNumber>

#include <aide/aidecore_export.h>
#include <aide/pluginid.hpp>

namespace aide
{
    /// A Plugin that another one declares in the "dependencies" of its
    /// plugin.json.
    struct AIDECORE_EXPORT PluginDependency
    {
        PluginId id;
        /// Null if any version will do; otherwise the same major version and
        /// at least this one.
        QVersionNumber minimumVersion;
        /// Whether the Plugin runs without it too.
        bool optional{false};

        /// Whether a Plugin of @p version satisfies the dependency.
        [[nodiscard]] bool accepts(const QVersionNumber& version) const;
    };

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
            /// Where the Plugin's Help Topics open; see helpBaseUrl().
            QUrl helpBaseUrl;
            QString copyright;
            QString license;
            std::vector<PluginDependency> dependencies;
            /// Whether enabling or disabling the Plugin takes effect only
            /// after a restart of the application.
            bool requiresRestart{false};
        };

        PluginDescriptor(PluginId id, QString name, QVersionNumber version,
                         QString vendor, OptionalFields optional);

        /// A Plugin Descriptor without any optional field.
        PluginDescriptor(PluginId id, QString name, QVersionNumber version,
                         QString vendor);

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

        /**
         * @brief The Plugin's Help Base URL: an http or https URL without a
         * query or fragment, or empty.
         *
         * The Plugin's Help Topic `<Plugin ID>/<rest>` opens on
         * `<helpBaseUrl>/<rest>/`; without it, on the client's help site at
         * `<client Help Base URL>/<Plugin ID>/<rest>/`.
         */
        [[nodiscard]] const QUrl& helpBaseUrl() const;

        [[nodiscard]] const QString& copyright() const;

        /// Preferably an SPDX identifier.
        [[nodiscard]] const QString& license() const;

        /// In the order the Plugin declares them.
        [[nodiscard]] const std::vector<PluginDependency>& dependencies() const;

        /// Whether enabling or disabling the Plugin takes effect only after a
        /// restart; "requiresRestart" in plugin.json, false if it is missing.
        [[nodiscard]] bool requiresRestart() const;

    private:
        struct Data;
        std::shared_ptr<const Data> m_data;
    };
} // namespace aide

#endif // AIDE_PLUGIN_DESCRIPTOR_HPP
