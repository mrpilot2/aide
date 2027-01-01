#ifndef SAMPLE_COMPANION_COMPANION_SETTINGS_PAGE_HPP
#define SAMPLE_COMPANION_COMPANION_SETTINGS_PAGE_HPP

#include <QCoreApplication>
#include <QPointer>
#include <QString>

#include <aide/helptopicid.hpp>
#include <aide/settings/settingspage.hpp>
#include <aide/settingsinterface.hpp>

class QLineEdit;

namespace sample_companion
{
    /// The Sample Companion plugin's page in the Settings dialog: the line
    /// "Add Line to Sample Note" adds.
    class CompanionSettingsPage : public aide::core::SettingsPage
    {
        Q_DECLARE_TR_FUNCTIONS(sample_companion::CompanionSettingsPage)

    public:
        /// @param settings the plugin's own, which must outlive the page.
        explicit CompanionSettingsPage(aide::SettingsInterface& settings);

        /// The line stored in @p settings, or the default one.
        [[nodiscard]] static QString line(aide::SettingsInterface& settings);

        [[nodiscard]] QStringList groupTitles() const override;
        [[nodiscard]] aide::HelpTopicId helpTopicId() const override;
        [[nodiscard]] QWidget* widget() override;
        [[nodiscard]] bool isModified() const override;
        void reset() override;
        void apply() override;

    private:
        aide::SettingsInterface& m_settings;
        // The Settings dialog owns the widget.
        QPointer<QWidget> m_widget;
        QPointer<QLineEdit> m_line;
    };
} // namespace sample_companion

#endif // SAMPLE_COMPANION_COMPANION_SETTINGS_PAGE_HPP
