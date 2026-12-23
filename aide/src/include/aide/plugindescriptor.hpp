#ifndef AIDE_PLUGIN_DESCRIPTOR_HPP
#define AIDE_PLUGIN_DESCRIPTOR_HPP

#include <memory>

#include <QString>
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
        PluginDescriptor(PluginId id, QString name, QVersionNumber version,
                         QString vendor);

        [[nodiscard]] const PluginId& id() const;

        [[nodiscard]] const QString& name() const;

        /// Always major.minor.patch.
        [[nodiscard]] const QVersionNumber& version() const;

        [[nodiscard]] const QString& vendor() const;

    private:
        struct Data;
        std::shared_ptr<const Data> m_data;
    };
} // namespace aide

#endif // AIDE_PLUGIN_DESCRIPTOR_HPP
