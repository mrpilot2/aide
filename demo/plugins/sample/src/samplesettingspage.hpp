#ifndef SAMPLE_SAMPLE_SETTINGS_PAGE_HPP
#define SAMPLE_SAMPLE_SETTINGS_PAGE_HPP

#include <QCoreApplication>
#include <QPointer>
#include <QString>

#include <aide/helptopicid.hpp>
#include <aide/settings/settingspage.hpp>
#include <aide/settingsinterface.hpp>

class QLineEdit;

namespace sample
{
    /// The Sample plugin's page in the Settings dialog: the greeting of
    /// "Say Hello".
    class SampleSettingsPage : public aide::core::SettingsPage
    {
        Q_DECLARE_TR_FUNCTIONS(sample::SampleSettingsPage)

    public:
        /// @param settings the plugin's own, which must outlive the page.
        explicit SampleSettingsPage(aide::SettingsInterface& settings);

        /// The greeting stored in @p settings, or the default one.
        [[nodiscard]] static QString greeting(
            aide::SettingsInterface& settings);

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
        QPointer<QLineEdit> m_greeting;
    };
} // namespace sample

#endif // SAMPLE_SAMPLE_SETTINGS_PAGE_HPP
