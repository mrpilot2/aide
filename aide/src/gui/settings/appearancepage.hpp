#ifndef AIDE_APPEARANCE_PAGE_HPP
#define AIDE_APPEARANCE_PAGE_HPP

#include <QWidget>

#include <aide/settings/settingspage.hpp>

#include "toolwindows/toolwindowappearance.hpp"

class QCheckBox;
class QComboBox;
class QFontComboBox;
class QSpinBox;

namespace aide
{
    class AppearanceManager;

    namespace gui
    {
        class AppearancePage
            : public QWidget
            , public core::SettingsPage
        {
            Q_OBJECT

        public:
            /**
             * @p toolWindows adds the Tool Windows section; pass it only
             * with Tool Windows on. It must outlive the page.
             */
            explicit AppearancePage(
                aide::AppearanceManager& manager,
                core::ToolWindowAppearanceSettings* toolWindows = nullptr,
                QWidget* parent                                 = nullptr);

            QWidget* widget() override;
            [[nodiscard]] bool isModified() const override;
            [[nodiscard]] QStringList groupTitles() const override;
            [[nodiscard]] HelpTopicId helpTopicId() const override;
            void reset() override;
            void apply() override;

        private:
            struct ToolWindowControls
            {
                QCheckBox* showBars{nullptr};
                QCheckBox* showNames{nullptr};
                QCheckBox* sideBySideLeft{nullptr};
                QCheckBox* sideBySideRight{nullptr};
                QCheckBox* widescreen{nullptr};
                QCheckBox* sizePerToolWindow{nullptr};
            };

            void syncControlsToManager();
            void onThemesChanged();
            void repopulateThemes();
            [[nodiscard]] bool isThemePicked() const;
            void addToolWindowsSection();
            void syncToolWindowControls();
            [[nodiscard]] core::ToolWindowAppearance shownToolWindowAppearance()
                const;
            [[nodiscard]] bool isToolWindowsSectionModified() const;

            aide::AppearanceManager& m_manager;
            QComboBox* m_themeCombo{nullptr};
            QFontComboBox* m_fontCombo{nullptr};
            QSpinBox* m_fontSizeSpinBox{nullptr};
            core::ToolWindowAppearanceSettings* m_toolWindows{nullptr};
            ToolWindowControls m_toolWindowControls;

            QString m_appliedTheme;
            // The user's unapplied pick when the registered Themes last
            // changed. It counts even if it is the active Theme by now.
            QString m_pendingThemePick;
            QString m_appliedFontFamily;
            int m_appliedFontSize{0};
        };
    } // namespace gui
} // namespace aide

#endif // AIDE_APPEARANCE_PAGE_HPP
