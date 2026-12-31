#include "samplesettingspage.hpp"

#include <QFormLayout>
#include <QLineEdit>
#include <QWidget>

#include <aide/hierarchicalid.hpp>

using sample::SampleSettingsPage;

namespace
{
    const aide::HierarchicalId& greetingKey()
    {
        static const aide::HierarchicalId key{"greeting"};
        return key;
    }
} // namespace

SampleSettingsPage::SampleSettingsPage(aide::SettingsInterface& settings)
    : SettingsPage{aide::HierarchicalId("Sample")}
    , m_settings{settings}
{}

QString SampleSettingsPage::greeting(aide::SettingsInterface& settings)
{
    const auto stored = settings.value(greetingKey()).toString();
    return stored.isEmpty() ? tr("Hello from the Sample plugin!") : stored;
}

QStringList SampleSettingsPage::groupTitles() const
{
    return {tr("Sample")};
}

aide::HelpTopicId SampleSettingsPage::helpTopicId() const
{
    return aide::HelpTopicId{QStringLiteral("org.aide.demo.sample/settings")};
}

QWidget* SampleSettingsPage::widget()
{
    if (m_widget.isNull()) {
        // NOLINTBEGIN(cppcoreguidelines-owning-memory): Qt parents own them.
        m_widget   = new QWidget;
        m_greeting = new QLineEdit;
        auto* form = new QFormLayout{m_widget};
        // NOLINTEND(cppcoreguidelines-owning-memory)
        form->addRow(tr("Greeting:"), m_greeting);
        reset();
    }
    return m_widget;
}

bool SampleSettingsPage::isModified() const
{
    return !m_greeting.isNull() && m_greeting->text() != greeting(m_settings);
}

void SampleSettingsPage::reset()
{
    if (!m_greeting.isNull()) { m_greeting->setText(greeting(m_settings)); }
}

void SampleSettingsPage::apply()
{
    if (m_greeting.isNull()) { return; }
    m_settings.setValue(greetingKey(), m_greeting->text());
    m_settings.save();
}
