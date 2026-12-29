#ifndef AIDE_PLUGINS_SETTINGS_PAGE_HPP
#define AIDE_PLUGINS_SETTINGS_PAGE_HPP

#include <QColor>
#include <QPointer>
#include <QWidget>

#include <aide/settings/settingspage.hpp>
#include <aide/urllauncherinterface.hpp>

#include "settings/plugins/pluginlistmodel.hpp"
#include "settings/plugins/pluginstatus.hpp"

class QTextBrowser;

namespace aide
{
    class AppearanceManager;
    class PluginListInterface;

    namespace widgets
    {
        class AideTreeView;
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
    // the selected one and a search of its own. Read-only: it changes no
    // Enabled Choice, so it is never modified. Follows pluginStateChanged().
    class PluginsSettingsPage
        : public QWidget
        , public core::SettingsPage
    {
        Q_OBJECT

    public:
        // @p appearance colours the states with its severity tokens; without
        // it, the palette's text colours are used.
        PluginsSettingsPage(const PluginListInterface& plugins,
                            core::PluginListModel::GroupDisplayName groupName,
                            UrlLauncherPtr urlLauncher,
                            const AppearanceManager* appearance = nullptr,
                            QWidget* parent                     = nullptr);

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
        UrlLauncherPtr m_urlLauncher;
        QPointer<const AppearanceManager> m_appearance;

        core::PluginListModel* m_model{nullptr};
        widgets::SearchLineEdit* m_search{nullptr};
        widgets::AideTreeView* m_tree{nullptr};
        QTextBrowser* m_details{nullptr};
    };
} // namespace aide::gui

#endif // AIDE_PLUGINS_SETTINGS_PAGE_HPP
