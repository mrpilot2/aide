#ifndef AIDE_SETTINGS_SANDBOX_HPP
#define AIDE_SETTINGS_SANDBOX_HPP

#include <QDir>
#include <QSettings>
#include <QString>
#include <QTemporaryDir>

namespace aide::test
{
    /**
     * @brief Points every QSettings of the process at a temporary directory
     * of its own, for as long as it lives.
     *
     * The test mains create one before any test runs, so no test reads or
     * writes the user's real settings, and two test processes running at
     * the same time never share a settings file. The directory is deleted
     * when the sandbox goes away.
     */
    class SettingsSandbox
    {
    public:
        SettingsSandbox()
        {
            if (!m_dir.isValid()) { return; }
            for (const auto format :
                 {QSettings::NativeFormat, QSettings::IniFormat}) {
                for (const auto scope :
                     {QSettings::UserScope, QSettings::SystemScope}) {
                    QSettings::setPath(format, scope, m_dir.path());
                }
            }
        }

        SettingsSandbox(const SettingsSandbox&)            = delete;
        SettingsSandbox& operator=(const SettingsSandbox&) = delete;
        SettingsSandbox(SettingsSandbox&&)                 = delete;
        SettingsSandbox& operator=(SettingsSandbox&&)      = delete;
        ~SettingsSandbox()                                 = default;

        /// The directory the settings are written to; empty if it could
        /// not be created.
        [[nodiscard]] QString path() const
        {
            return m_dir.isValid() ? m_dir.path() : QString{};
        }

    private:
        QTemporaryDir m_dir{QDir::tempPath() +
                            QStringLiteral("/aide_test_settings-XXXXXX")};
    };
} // namespace aide::test

#endif // AIDE_SETTINGS_SANDBOX_HPP
