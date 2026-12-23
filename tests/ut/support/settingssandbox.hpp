#ifndef AIDE_SETTINGS_SANDBOX_HPP
#define AIDE_SETTINGS_SANDBOX_HPP

#include <memory>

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
     * QSettings::setPath() has no effect on NativeFormat on macOS
     * (CFPreferences) and Windows (the registry), so the sandbox also makes
     * IniFormat the default format. A QSettings must therefore be opened
     * with QSettings::defaultFormat() (see openSettings()), never through the
     * (organization, application) constructor, which always uses
     * NativeFormat.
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
            QSettings::setDefaultFormat(QSettings::IniFormat);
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

        /// The settings of @p organization's @p application in the
        /// sandbox.
        [[nodiscard]] static std::unique_ptr<QSettings> openSettings(
            const QString& organization, const QString& application)
        {
            return std::make_unique<QSettings>(QSettings::defaultFormat(),
                                               QSettings::UserScope,
                                               organization, application);
        }

    private:
        QTemporaryDir m_dir{QDir::tempPath() +
                            QStringLiteral("/aide_test_settings-XXXXXX")};
    };
} // namespace aide::test

#endif // AIDE_SETTINGS_SANDBOX_HPP
