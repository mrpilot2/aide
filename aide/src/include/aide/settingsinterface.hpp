#ifndef AIDE_SETTINGS_INTERFACE_HPP
#define AIDE_SETTINGS_INTERFACE_HPP

#include <QVariant>

#include <aide/aidecore_export.h>

namespace aide
{
    class HierarchicalId;

    class AIDECORE_EXPORT SettingsInterface
    {
    public:
        virtual ~SettingsInterface();

        virtual void setValue(const HierarchicalId& key,
                              const QVariant& value) = 0;

        virtual QVariant value(const HierarchicalId& key) = 0;

        virtual QVariant value(const HierarchicalId& key,
                               const QVariant& defaultValue) = 0;

        virtual void removeKey(const HierarchicalId& key) = 0;

        virtual void save() = 0;
        virtual void load() = 0;

    protected:
        SettingsInterface()                                    = default;
        SettingsInterface(const SettingsInterface&)            = default;
        SettingsInterface& operator=(const SettingsInterface&) = default;
        SettingsInterface(SettingsInterface&&)                 = default;
        SettingsInterface& operator=(SettingsInterface&&)      = default;
    };
} // namespace aide

#endif // AIDE_SETTINGS_INTERFACE_HPP
