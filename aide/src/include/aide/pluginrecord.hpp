#ifndef AIDE_PLUGIN_RECORD_HPP
#define AIDE_PLUGIN_RECORD_HPP

#include <cstdint>
#include <vector>

#include <QString>
#include <QStringList>

#include <aide/aidecore_export.h>
#include <aide/plugindescriptor.hpp>

namespace aide
{
    /// What has become of a Plugin in the current session.
    enum class PluginState : std::uint8_t
    {
        /// Its Plugin Descriptor is unusable, its folder holds another plugin
        /// too, or its Install Location holds another copy; never loaded.
        Invalid,
        /// Built for something else than this application, or refused by the
        /// client's filter; never loaded.
        Incompatible,
        NotRunning,
        Running,
        /// Couldn't be loaded, started or stopped.
        Failed,
    };

    /// A Plugin aIDE found, or a Required Plugin it didn't find.
    struct AIDECORE_EXPORT PluginRecord
    {
        /// Empty if the Plugin is missing.
        QString libraryPath;
        /// If the Plugin is Invalid, required fields may be empty; if it is
        /// missing, all but the Plugin ID are.
        PluginDescriptor descriptor;
        PluginState state{PluginState::NotRunning};
        /// Why the Plugin doesn't run, for the user; empty if it runs or is
        /// disabled.
        QString reason;
        /// The further reasons why it is Invalid or Incompatible.
        QStringList details;
        /// The user's Enabled Choice, or the client's default if the user
        /// made none. A Required Plugin runs even if this is false.
        bool enabled{true};
        /// Whether it is a Required Plugin, or a required dependency of one.
        bool required{false};
        /// "Restart required": the Plugin runs and shouldn't, or the other way
        /// round, or runs with other Optional Dependencies than it would get
        /// now, because a changed Enabled Choice takes effect only after a
        /// restart. Switching the choice back removes it.
        bool restartRequired{false};
        /// The Required Plugins that need it, directly or through other
        /// Plugins, which makes it required too; empty if the client requires
        /// it itself or nothing does.
        // Initialized, so that designated initializers may leave it out.
        // NOLINTNEXTLINE(readability-redundant-member-init)
        std::vector<PluginId> requiredBy{};

        /// The Plugin's name; the file name if it has no usable one, the
        /// Plugin ID if it is missing.
        [[nodiscard]] QString displayName() const;
    };
} // namespace aide

#endif // AIDE_PLUGIN_RECORD_HPP
