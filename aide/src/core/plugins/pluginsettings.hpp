#ifndef AIDE_PLUGIN_SETTINGS_HPP
#define AIDE_PLUGIN_SETTINGS_HPP

#include <aide/hierarchicalid.hpp>
#include <aide/settingsinterface.hpp>

namespace aide::core
{
    /// The part `Plugins/<Plugin ID>` of a settings store.
    class PluginSettings : public SettingsInterface
    {
    public:
        /// @param store must outlive this object, like @p pluginId.
        PluginSettings(SettingsInterface& store, const char* pluginId);

        void setValue(const HierarchicalId& key,
                      const QVariant& value) override;

        QVariant value(const HierarchicalId& key) override;

        QVariant value(const HierarchicalId& key,
                       const QVariant& defaultValue) override;

        void removeKey(const HierarchicalId& key) override;

        void save() override;
        void load() override;

    private:
        [[nodiscard]] HierarchicalId keyInStore(
            const HierarchicalId& key) const;

        SettingsInterface& m_store;
        HierarchicalId m_group;
    };
} // namespace aide::core

#endif // AIDE_PLUGIN_SETTINGS_HPP
