#include "companionsettingspage.hpp"

#include <QFormLayout>
#include <QLineEdit>
#include <QWidget>

#include <aide/hierarchicalid.hpp>

#include "companionhelptopics.hpp"

using sample_companion::CompanionSettingsPage;

namespace
{
    const aide::HierarchicalId& lineKey()
    {
        static const aide::HierarchicalId key{"line"};
        return key;
    }
} // namespace

CompanionSettingsPage::CompanionSettingsPage(aide::SettingsInterface& settings)
    : SettingsPage{aide::HierarchicalId("Sample Companion")}
    , m_settings{settings}
{}

QString CompanionSettingsPage::line(aide::SettingsInterface& settings)
{
    const auto stored = settings.value(lineKey()).toString();
    return stored.isEmpty() ? tr("Added by the Sample Companion plugin.")
                            : stored;
}

QStringList CompanionSettingsPage::groupTitles() const
{
    return {tr("Sample Companion")};
}

aide::HelpTopicId CompanionSettingsPage::helpTopicId() const
{
    return settingsHelpTopic();
}

QWidget* CompanionSettingsPage::widget()
{
    if (m_widget.isNull()) {
        // NOLINTBEGIN(cppcoreguidelines-owning-memory): Qt parents own them.
        m_widget   = new QWidget;
        m_line     = new QLineEdit;
        auto* form = new QFormLayout{m_widget};
        // NOLINTEND(cppcoreguidelines-owning-memory)
        form->addRow(tr("Line to add:"), m_line);
        reset();
    }
    return m_widget;
}

bool CompanionSettingsPage::isModified() const
{
    return !m_line.isNull() && m_line->text() != line(m_settings);
}

void CompanionSettingsPage::reset()
{
    if (!m_line.isNull()) { m_line->setText(line(m_settings)); }
}

void CompanionSettingsPage::apply()
{
    if (m_line.isNull()) { return; }
    m_settings.setValue(lineKey(), m_line->text());
    m_settings.save();
}
