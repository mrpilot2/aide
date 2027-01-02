#ifndef AIDE_PLUGINS_SETTINGS_PAGE_HPP
#define AIDE_PLUGINS_SETTINGS_PAGE_HPP

#include <functional>
#include <memory>

#include <QColor>
#include <QPointer>
#include <QWidget>

#include <aide/settings/settingspage.hpp>
#include <aide/urllauncherinterface.hpp>

#include "settings/plugins/pluginchoices.hpp"
#include "settings/plugins/pluginlistmodel.hpp"
#include "settings/plugins/pluginspageprompts.hpp"
#include "settings/plugins/pluginstatus.hpp"

class QSplitter;
class QTextBrowser;
class QVBoxLayout;

namespace aide
{
    class AppearanceManager;
    class PluginListInterface;
    class SettingsInterface;

    namespace widgets
    {
        class AideTreeView;
        class Banner;
        class SearchLineEdit;
    } // namespace widgets

    namespace core
    {
        struct PluginDetails;
    } // namespace core
} // namespace aide

namespace aide::gui
{
    // The built-in Plugins settings page (Feature::PluginsSettingsPage): the
    // Plugins status-first, with "Needs attention" on top, a detail pane for
    // the selected one and a search of its own. Follows pluginStateChanged().
    //
    // The check boxes of the rows change pending Enabled Choices, after
    // asking about what else changes with them; apply() hands them to the
    // PluginChoiceApplier, reset() drops them. Banners count the pending
    // choices and name the Plugins that need a restart.
    class PluginsSettingsPage
        : public QWidget
        , public core::SettingsPage
    {
        Q_OBJECT

    public:
        // @p appearance colours the states with its severity tokens; without
        // it, the palette's text colours are used.
        PluginsSettingsPage(const PluginListInterface& plugins,
                            core::PluginChoiceApplier& applier,
                            core::PluginListModel::GroupDisplayName groupName,
                            UrlLauncherPtr urlLauncher,
                            const AppearanceManager* appearance = nullptr,
                            QWidget* parent                     = nullptr);

        // Shows "Restart Now" in the restart banner, which calls @p restart.
        void setRestartFunction(std::function<void()> restart);

        // Start Without Plugins: a banner says that no Plugin runs and that
        // changes take effect after a restart.
        void setStartedWithoutPlugins(bool startedWithoutPlugins);

        // Restores the position of the splitter between the list and the
        // detail pane from @p settings, and stores it there when it moves.
        void setStateSettings(SettingsInterface& settings);

        // Replaces the message boxes; for tests.
        void setPrompts(std::unique_ptr<PluginsPagePrompts> prompts);

        QWidget* widget() override;
        [[nodiscard]] bool isModified() const override;
        [[nodiscard]] QStringList groupTitles() const override;
        [[nodiscard]] HelpTopicId helpTopicId() const override;
        void reset() override;
        void apply() override;

        [[nodiscard]] bool matches(const QString& pattern) override;
        [[nodiscard]] double score(const QStringList& words) override;

    private:
        void reload();
        // After the user clicked the check box of the Plugin @p id.
        void requestChoice(const PluginId& id, bool enabled);
        [[nodiscard]] bool confirmDisabling(
            const PluginId& id, const core::PluginChoiceCascade& cascade);
        [[nodiscard]] bool confirmEnabling(
            const core::PluginChoiceCascade& cascade);
        [[nodiscard]] QString namesOf(const std::vector<PluginId>& ids) const;
        void tellAbout(const core::AppliedChoices& applied);
        void updateBanners();
        void filter(const QString& pattern);
        // After a reset of the model: expands the sections, scrolls back to
        // @p scrollPosition and selects @p id, or else the first Plugin.
        void restoreView(const PluginId& id, int scrollPosition);
        void showDetails();
        [[nodiscard]] PluginId selectedPlugin() const;
        [[nodiscard]] QString detailsHtml(
            const core::PluginDetails& details) const;
        [[nodiscard]] QColor toneColor(core::PluginStatusTone tone) const;

        const PluginListInterface& m_plugins;
        core::PluginChoiceApplier& m_applier;
        UrlLauncherPtr m_urlLauncher;
        std::function<void()> m_restart;
        std::unique_ptr<PluginsPagePrompts> m_prompts;
        QPointer<const AppearanceManager> m_appearance;

        core::PluginListModel* m_model{nullptr};
        widgets::SearchLineEdit* m_search{nullptr};
        widgets::AideTreeView* m_tree{nullptr};
        QTextBrowser* m_details{nullptr};
        QSplitter* m_splitter{nullptr};
        SettingsInterface* m_stateSettings{nullptr};
        QVBoxLayout* m_banners{nullptr};
        QPointer<widgets::Banner> m_pendingBanner;
        QPointer<widgets::Banner> m_restartBanner;
        QPointer<widgets::Banner> m_withoutPluginsBanner;
    };
} // namespace aide::gui

#endif // AIDE_PLUGINS_SETTINGS_PAGE_HPP
