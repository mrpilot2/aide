#include "appearancepage.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QFontComboBox>
#include <QFormLayout>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

#include "aide/appearancemanager.hpp"
#include "aide/gui/widgets/aidegroupbox.hpp"
#include "aide/hierarchicalid.hpp"

namespace
{
    constexpr int MIN_FONT_SIZE = 6;
    constexpr int MAX_FONT_SIZE = 32;
} // namespace

using aide::gui::AppearancePage;

AppearancePage::AppearancePage(aide::AppearanceManager& manager,
                               core::ToolWindowAppearanceSettings* toolWindows,
                               QWidget* parent)
    : QWidget(parent)
    , core::SettingsPage(HierarchicalId("Appearance & Behavior")("Appearance"))
    , m_manager(manager)
    , m_themeCombo(new QComboBox(this))
    , m_fontCombo(new QFontComboBox(this))
    , m_fontSizeSpinBox(new QSpinBox(this))
    , m_toolWindows(toolWindows)
{
    m_fontCombo->setFontFilters(QFontComboBox::ScalableFonts);

    m_fontSizeSpinBox->setRange(MIN_FONT_SIZE, MAX_FONT_SIZE);
    m_fontSizeSpinBox->setSuffix(" pt");

    auto* layout = new QFormLayout(this);
    layout->addRow(tr("Theme:"), m_themeCombo);
    layout->addRow(tr("Font:"), m_fontCombo);
    layout->addRow(tr("Size:"), m_fontSizeSpinBox);
    setLayout(layout);
    if (m_toolWindows != nullptr) { addToolWindowsSection(); }

    syncControlsToManager();

    connect(&m_manager, &AppearanceManager::themesChanged, this,
            &AppearancePage::onThemesChanged);
}

void AppearancePage::addToolWindowsSection()
{
    auto* section = new widgets::AideGroupBox(tr("Tool Windows"), this);
    section->setObjectName("aide_toolWindowsSection");
    auto* sectionLayout = new QVBoxLayout(section);

    const auto addOption = [section, sectionLayout](const QString& text,
                                                    const char* name) {
        auto* box = new QCheckBox(text, section);
        box->setObjectName(name);
        sectionLayout->addWidget(box);
        return box;
    };
    m_toolWindowControls = ToolWindowControls{
        .showBars =
            addOption(tr("Show tool window bars"), "aide_showToolWindowBars"),
        .showNames =
            addOption(tr("Show tool window names"), "aide_showToolWindowNames"),
        .sideBySideLeft    = addOption(tr("Side-by-side layout on the left"),
                                       "aide_sideBySideLeft"),
        .sideBySideRight   = addOption(tr("Side-by-side layout on the right"),
                                       "aide_sideBySideRight"),
        .widescreen        = addOption(tr("Widescreen tool window layout"),
                                       "aide_widescreenToolWindows"),
        .sizePerToolWindow = addOption(tr("Remember size for each tool window"),
                                       "aide_rememberToolWindowSizes"),
    };

    if (auto* form = qobject_cast<QFormLayout*>(layout()); form != nullptr) {
        form->addRow(section);
    }
}

aide::core::ToolWindowAppearance AppearancePage::shownToolWindowAppearance()
    const
{
    const auto& controls = m_toolWindowControls;
    return core::ToolWindowAppearance{
        .showBars          = controls.showBars->isChecked(),
        .showNames         = controls.showNames->isChecked(),
        .sideBySideLeft    = controls.sideBySideLeft->isChecked(),
        .sideBySideRight   = controls.sideBySideRight->isChecked(),
        .widescreen        = controls.widescreen->isChecked(),
        .sizePerToolWindow = controls.sizePerToolWindow->isChecked(),
    };
}

void AppearancePage::syncToolWindowControls()
{
    if (m_toolWindows == nullptr) { return; }
    const auto& current  = m_toolWindows->current();
    const auto& controls = m_toolWindowControls;
    controls.showBars->setChecked(current.showBars);
    controls.showNames->setChecked(current.showNames);
    controls.sideBySideLeft->setChecked(current.sideBySideLeft);
    controls.sideBySideRight->setChecked(current.sideBySideRight);
    controls.widescreen->setChecked(current.widescreen);
    controls.sizePerToolWindow->setChecked(current.sizePerToolWindow);
}

bool AppearancePage::isToolWindowsSectionModified() const
{
    return m_toolWindows != nullptr &&
           shownToolWindowAppearance() != m_toolWindows->current();
}

QWidget* AppearancePage::widget()
{
    return this;
}

bool AppearancePage::isModified() const
{
    return m_themeCombo->currentText() != m_appliedTheme ||
           m_fontCombo->currentFont().family() != m_appliedFontFamily ||
           m_fontSizeSpinBox->value() != m_appliedFontSize ||
           isToolWindowsSectionModified();
}

aide::HelpTopicId AppearancePage::helpTopicId() const
{
    return HelpTopicId{QStringLiteral("appearance")};
}

QStringList AppearancePage::groupTitles() const
{
    return {tr("Appearance & Behavior"), tr("Appearance")};
}

void AppearancePage::syncControlsToManager()
{
    const QSignalBlocker blocker(m_themeCombo);
    m_themeCombo->clear();
    m_themeCombo->addItems(m_manager.themeNames());

    m_themeCombo->setCurrentText(m_manager.activeThemeName());
    m_fontCombo->setCurrentFont(QFont{m_manager.activeFont().family()});
    m_fontSizeSpinBox->setValue(m_manager.activeFont().pointSize());

    // Capture the baseline from the controls rather than the manager: a
    // QFontComboBox snaps setCurrentFont() to the nearest available font, so
    // the manager's family may not match the control's resulting font.
    m_appliedTheme      = m_themeCombo->currentText();
    m_appliedFontFamily = m_fontCombo->currentFont().family();
    m_appliedFontSize   = m_fontSizeSpinBox->value();

    syncToolWindowControls();
}

void AppearancePage::onThemesChanged()
{
    const auto selected          = m_themeCombo->currentText();
    const auto hasUnappliedTheme = selected != m_appliedTheme;

    const QSignalBlocker blocker(m_themeCombo);
    m_themeCombo->clear();
    m_themeCombo->addItems(m_manager.themeNames());

    // Removing the active Theme, or registering the saved one, changes the
    // active Theme too. An unapplied choice that still exists stays.
    m_appliedTheme = m_manager.activeThemeName();
    m_themeCombo->setCurrentText(m_appliedTheme);
    if (hasUnappliedTheme) { m_themeCombo->setCurrentText(selected); }
}

void AppearancePage::reset()
{
    syncControlsToManager();
}

void AppearancePage::apply()
{
    m_manager.applyAppearance(m_themeCombo->currentText(),
                              m_fontCombo->currentFont().family(),
                              m_fontSizeSpinBox->value());

    m_appliedTheme      = m_themeCombo->currentText();
    m_appliedFontFamily = m_fontCombo->currentFont().family();
    m_appliedFontSize   = m_fontSizeSpinBox->value();

    if (isToolWindowsSectionModified()) {
        m_toolWindows->apply(shownToolWindowAppearance());
    }
}
