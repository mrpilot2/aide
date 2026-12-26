#ifndef AIDE_ENABLED_CHOICES_HPP
#define AIDE_ENABLED_CHOICES_HPP

#include <optional>

namespace aide
{
    class PluginId;
    class SettingsInterface;
} // namespace aide

namespace aide::core
{
    /// The user's saved Enabled Choices. Only choices the user made belong
    /// here, so that other Plugins follow the client's current default.
    class EnabledChoices
    {
    public:
        /// @param settings the versionable settings.
        explicit EnabledChoices(SettingsInterface& settings);

        /// Nothing if the user made no choice.
        [[nodiscard]] std::optional<bool> choice(const PluginId& id) const;

        void save(const PluginId& id, bool enabled);

    private:
        SettingsInterface* m_settings;
    };
} // namespace aide::core

#endif // AIDE_ENABLED_CHOICES_HPP
