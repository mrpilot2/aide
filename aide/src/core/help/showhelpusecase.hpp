#ifndef AIDE_SHOW_HELP_USE_CASE_HPP
#define AIDE_SHOW_HELP_USE_CASE_HPP

#include <functional>
#include <map>
#include <optional>
#include <set>
#include <vector>

#include <QUrl>

#include <aide/applicationconfig.hpp>
#include <aide/helptopicid.hpp>
#include <aide/loggerinterface.hpp>
#include <aide/pluginid.hpp>
#include <aide/settings/settingspageregistry.hpp>
#include <aide/urllauncherinterface.hpp>

namespace aide::core
{
    // Resolves Help Topics against the client's ApplicationConfig and opens
    // the resulting Help Page in the browser.
    //
    // A Help Topic opens on the help site of its owner, found after the
    // client's remap: a running Plugin with a Help Base URL owns the topics
    // `<Plugin ID>/<rest>`, which open on `<its base>/<rest>/`; every other
    // topic opens on `<client Help Base URL>/<topic ID>/`.
    //
    // Help is active when Feature::Help is enabled and either a client Help
    // Base URL is set or Feature::Plugins is enabled; without the client's
    // URL only Plugin topics open, and there are no Help Contents. The
    // feature being on without a URL is not an error, which is logged once,
    // at construction.
    // cppcheck-suppress noConstructor
    class ShowHelpUseCase
    {
    public:
        // Supplies more Help Topics for declaredHelpTopics(), as declared
        // (before disabling or remapping).
        using HelpTopicSource = std::function<std::vector<HelpTopicId>()>;

        // @p registry supplies the settings pages' Help Topics for
        // declaredHelpTopics(); it must outlive the use case.
        ShowHelpUseCase(ApplicationConfig config, UrlLauncherPtr launcher,
                        LoggerPtr logger, const SettingsPageRegistry& registry);

        // True when some Help Page can open: Feature::Help is enabled and a
        // client Help Base URL is set or Feature::Plugins is enabled.
        [[nodiscard]] bool isHelpActive() const;

        // The same rule for a config alone, for callers that hold only the
        // config (MainWindow gates the Context Help action on it).
        [[nodiscard]] static bool isHelpActive(const ApplicationConfig& config);

        // True when Feature::Help is enabled and a client Help Base URL is
        // set, so Help Contents can open.
        [[nodiscard]] bool hasHelpContents() const;

        // The same rule for a config alone (MainWindow gates the Help
        // Contents action on it).
        [[nodiscard]] static bool hasHelpContents(
            const ApplicationConfig& config);

        // True when Feature::Help is enabled, the topic is non-empty and not
        // disabled, and the site it opens on is known. Disabling is checked
        // against the declared ID, before any remap.
        [[nodiscard]] bool isHelpAvailable(const HelpTopicId& id) const;

        // Opens the topic (after remapping) on its owner's site, see above.
        // Returns false, launching nothing, when the topic is not available.
        bool showHelp(const HelpTopicId& id) const;

        // The same, scrolled to the section @p fragment of the Help Page:
        // <Help Base URL>/<topic-id>/#<fragment>.
        bool showHelp(const HelpTopicId& id, const QString& fragment) const;

        // Opens the client's Help Base URL root. Returns false, launching
        // nothing, when hasHelpContents() is false.
        bool showHelpContents() const;

        // Context Help for the topic resolved from the focused widget (see
        // gui/contexthelptopic.hpp): opens it when available, else Help
        // Contents. Returns false, launching nothing, when neither is.
        // The first time a topic was never declared (see
        // declaredHelpTopics()), a warning is logged once for that topic.
        bool showContextHelp(const HelpTopicId& resolvedTopic) const;

        // Makes the running Plugin @p id own the topics `<id>/<rest>`, which
        // open on @p helpBaseUrl, or on the client's site if it is empty.
        void addPlugin(const PluginId& id, const QUrl& helpBaseUrl);

        // Declares the Help Topic @p topic of the Plugin @p id, added with
        // addPlugin(); ignored for others or an empty topic. The caller
        // checks that @p topic starts with `<id>/`.
        void declarePluginHelpTopic(const PluginId& id,
                                    const HelpTopicId& topic);

        // Forgets the Plugin @p id and the topics it declared.
        void removePlugin(const PluginId& id);

        // Called after addPlugin() and removePlugin(), which may change
        // which topics are available (the Tool Window Manager refreshes the
        // Help entries of its options menus). Replaces the previous one.
        void setHelpSitesChangedHandler(std::function<void()> handler);

        // Adds @p source to the topics declaredHelpTopics() lists (the Tool
        // Window Manager adds the registered Tool Windows' topics). It is
        // asked on every call, so it must outlive the use case.
        void addHelpTopicSource(HelpTopicSource source);

        // Every Help Topic the application resolves to on the client's help
        // site, sorted and de-duplicated: the registered settings pages'
        // topics, the config's declared widget topics, those of every added
        // source and those the running Plugins declared, minus disabled ones
        // (checked against the declared ID), with remaps applied one step,
        // minus those opening on a Plugin's own site.
        // Independent of whether help is active.
        [[nodiscard]] std::vector<HelpTopicId> declaredHelpTopics() const;

        // The same topics that open on the help site of the running Plugin
        // @p id, as full IDs (`<id>/<rest>`, after remapping); empty if the
        // Plugin doesn't run or has no Help Base URL.
        [[nodiscard]] std::vector<HelpTopicId> declaredHelpTopics(
            const PluginId& id) const;

    private:
        struct PluginHelp
        {
            QUrl baseUrl;
            std::vector<HelpTopicId> topics;
        };

        // The help site of the running Plugin that owns a resolved topic.
        struct SiteOwner
        {
            const PluginId* id{nullptr};
            const QUrl* baseUrl{nullptr};
        };

        // Where @p id points after the client's config is applied: empty if
        // @p id is empty or disabled, otherwise its (one-step) remap target.
        [[nodiscard]] HelpTopicId resolvedHelpTopic(
            const HelpTopicId& id) const;

        // The settings pages', declared widget and added sources' topics as
        // declared: before disabling or remapping, possibly with duplicates.
        [[nodiscard]] std::vector<HelpTopicId> unresolvedDeclaredHelpTopics()
            const;

        // The running Plugin with a Help Base URL that owns the resolved
        // topic @p resolved, if any.
        [[nodiscard]] std::optional<SiteOwner> siteOwner(
            const HelpTopicId& resolved) const;

        // The Help Page of the resolved topic @p resolved on its owner's
        // site; empty if that site is unknown.
        [[nodiscard]] QUrl helpPageUrl(const HelpTopicId& resolved) const;

        // The resolved declared topics that open on the site of @p owner,
        // or on the client's site if it is empty; sorted and de-duplicated.
        [[nodiscard]] std::vector<HelpTopicId> declaredHelpTopicsOnSiteOf(
            const std::optional<PluginId>& owner) const;

        void warnOnceIfUndeclared(const HelpTopicId& id) const;

        [[nodiscard]] static QUrl withTrailingSlash(const QUrl& baseUrl);

        bool open(const QUrl& url) const;

        ApplicationConfig m_config;
        UrlLauncherPtr m_launcher;
        LoggerPtr m_logger;
        const SettingsPageRegistry& m_registry;
        std::vector<HelpTopicSource> m_helpTopicSources;
        std::map<PluginId, PluginHelp> m_plugins;
        std::function<void()> m_helpSitesChanged;
        mutable std::set<HelpTopicId> m_warnedUndeclaredTopics;
    };
} // namespace aide::core

#endif // AIDE_SHOW_HELP_USE_CASE_HPP
