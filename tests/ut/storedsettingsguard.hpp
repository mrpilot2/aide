#ifndef AIDE_STORED_SETTINGS_GUARD_HPP
#define AIDE_STORED_SETTINGS_GUARD_HPP

#include <memory>

#include <QSettings>
#include <QString>
#include <QVariant>

#include "settingssandbox.hpp"

namespace aide::test
{
    /// The organization and application name the [Application] tests use.
    inline constexpr const char* TEST_ORGANIZATION{"aide_company"};
    inline constexpr const char* TEST_APPLICATION{"aide_test"};

    /**
     * @brief Starts a test with empty stored settings and leaves none
     * behind, for tests that restart an Application or read what it stored.
     *
     * The test mains already put all settings in a per-process sandbox
     * (SettingsSandbox); this guard empties the test application's two
     * settings stores at the start and the end of a test, so tests don't
     * see each other's arrangement, and lets the main window close without
     * the exit confirmation.
     */
    class StoredSettingsGuard
    {
    public:
        StoredSettingsGuard()
        {
            clearAll();
            openSettings(true)->setValue("System/Behavior/AskExitConfirmation",
                                         false);
        }

        ~StoredSettingsGuard() { clearAll(); }

        StoredSettingsGuard(const StoredSettingsGuard&)            = delete;
        StoredSettingsGuard& operator=(const StoredSettingsGuard&) = delete;
        StoredSettingsGuard(StoredSettingsGuard&&)                 = delete;
        StoredSettingsGuard& operator=(StoredSettingsGuard&&)      = delete;

        /// The test application's versionable or unversionable settings,
        /// as aIDE stores them through QSettings.
        static std::unique_ptr<QSettings> openSettings(bool versionable)
        {
            return SettingsSandbox::openSettings(
                TEST_ORGANIZATION,
                versionable ? QString(TEST_APPLICATION)
                            : QString(TEST_APPLICATION) + "_unversionable");
        }

        /// Stores @p value under @p key in the unversionable settings.
        static void store(const char* key, const QVariant& value)
        {
            openSettings(false)->setValue(key, value);
        }

    private:
        static void clearAll()
        {
            for (const bool versionable : {true, false}) {
                openSettings(versionable)->clear();
            }
        }
    };
} // namespace aide::test

#endif // AIDE_STORED_SETTINGS_GUARD_HPP
