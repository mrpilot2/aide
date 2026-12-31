#include "showhelpusecase.hpp"

#include <algorithm>
#include <map>
#include <optional>
#include <ranges>
#include <utility>

#include <QUrl>

using aide::HelpTopicId;
using aide::PluginId;
using aide::core::ShowHelpUseCase;

ShowHelpUseCase::ShowHelpUseCase(ApplicationConfig config,
                                 UrlLauncherPtr launcher, LoggerPtr logger,
                                 const SettingsPageRegistry& registry)
    : m_config(std::move(config))
    , m_launcher(std::move(launcher))
    , m_logger(std::move(logger))
    , m_registry(registry)
{
    if (!m_config.isEnabled(ApplicationConfig::Feature::Help) ||
        !m_config.helpBaseUrl().isEmpty()) {
        return;
    }
    if (m_config.isEnabled(ApplicationConfig::Feature::Plugins)) {
        m_logger->info(
            "Help is enabled but no Help Base URL is set, so only the Help "
            "Topics of plugins with their own Help Base URL open");
    } else {
        m_logger->info(
            "Help is enabled but no Help Base URL is set, so help is "
            "inactive");
    }
}

bool ShowHelpUseCase::isHelpAvailable(const HelpTopicId& id) const
{
    if (!m_config.isEnabled(ApplicationConfig::Feature::Help)) { return false; }
    const auto resolved = resolvedHelpTopic(id);
    return !resolved.isEmpty() && !helpPageUrl(resolved).isEmpty();
}

HelpTopicId ShowHelpUseCase::resolvedHelpTopic(const HelpTopicId& id) const
{
    if (id.isEmpty() || m_config.isHelpTopicDisabled(id)) { return {}; }
    return m_config.remappedHelpTopic(id);
}

bool ShowHelpUseCase::showHelp(const HelpTopicId& id) const
{
    return showHelp(id, {});
}

bool ShowHelpUseCase::showHelp(const HelpTopicId& id,
                               const QString& fragment) const
{
    if (!isHelpAvailable(id)) { return false; }

    QUrl url = helpPageUrl(resolvedHelpTopic(id));
    if (!fragment.isEmpty()) { url.setFragment(fragment); }
    return open(url);
}

bool ShowHelpUseCase::showHelpContents() const
{
    if (!hasHelpContents()) { return false; }

    return open(withTrailingSlash(m_config.helpBaseUrl()));
}

bool ShowHelpUseCase::showContextHelp(const HelpTopicId& resolvedTopic) const
{
    warnOnceIfUndeclared(resolvedTopic);
    if (isHelpAvailable(resolvedTopic)) { return showHelp(resolvedTopic); }
    return showHelpContents();
}

bool ShowHelpUseCase::isHelpActive() const
{
    return isHelpActive(m_config);
}

bool ShowHelpUseCase::isHelpActive(const ApplicationConfig& config)
{
    return hasHelpContents(config) ||
           (config.isEnabled(ApplicationConfig::Feature::Help) &&
            config.isEnabled(ApplicationConfig::Feature::Plugins));
}

bool ShowHelpUseCase::hasHelpContents() const
{
    return hasHelpContents(m_config);
}

bool ShowHelpUseCase::hasHelpContents(const ApplicationConfig& config)
{
    return config.isEnabled(ApplicationConfig::Feature::Help) &&
           !config.helpBaseUrl().isEmpty();
}

std::optional<PluginId> ShowHelpUseCase::siteOwner(
    const HelpTopicId& resolved) const
{
    const auto& value = resolved.value();
    const auto slash  = value.indexOf('/');
    if (slash <= 0) { return std::nullopt; }

    const auto it = m_plugins.find(PluginId{value.first(slash)});
    if (it == m_plugins.end() || it->second.baseUrl.isEmpty()) {
        return std::nullopt;
    }
    return it->first;
}

QUrl ShowHelpUseCase::helpPageUrl(const HelpTopicId& resolved) const
{
    QUrl url;
    QString path;
    if (const auto owner = siteOwner(resolved)) {
        url  = withTrailingSlash(m_plugins.at(*owner).baseUrl);
        path = resolved.value().sliced(owner->value().size() + 1);
    } else if (!m_config.helpBaseUrl().isEmpty()) {
        url  = withTrailingSlash(m_config.helpBaseUrl());
        path = resolved.value();
    } else {
        return {};
    }
    // A Plugin's topic "<id>/" is its site's root.
    if (!path.isEmpty()) { url.setPath(url.path() + path + '/'); }
    return url;
}

QUrl ShowHelpUseCase::withTrailingSlash(const QUrl& baseUrl)
{
    QUrl url(baseUrl);
    if (!url.path().endsWith('/')) { url.setPath(url.path() + '/'); }
    return url;
}

bool ShowHelpUseCase::open(const QUrl& url) const
{
    const auto urlString = url.toString().toStdString();
    if (m_launcher->openUrl(urlString)) { return true; }

    m_logger->warn("Could not open the browser to show help at {}", urlString);
    return false;
}

void ShowHelpUseCase::addHelpTopicSource(HelpTopicSource source)
{
    if (source) { m_helpTopicSources.push_back(std::move(source)); }
}

void ShowHelpUseCase::addPlugin(const PluginId& id, const QUrl& helpBaseUrl)
{
    m_plugins[id] = PluginHelp{.baseUrl = helpBaseUrl, .topics = {}};
}

void ShowHelpUseCase::declarePluginHelpTopic(const PluginId& id,
                                             const HelpTopicId& topic)
{
    const auto it = m_plugins.find(id);
    if (it == m_plugins.end() || topic.isEmpty()) { return; }
    it->second.topics.push_back(topic);
}

void ShowHelpUseCase::removePlugin(const PluginId& id)
{
    m_plugins.erase(id);
}

std::vector<HelpTopicId> ShowHelpUseCase::declaredHelpTopics() const
{
    std::vector<HelpTopicId> topics;
    for (const auto& [topic, owner] : resolvedDeclaredHelpTopics()) {
        if (!owner) { topics.push_back(topic); }
    }
    return topics;
}

std::vector<HelpTopicId> ShowHelpUseCase::declaredHelpTopics(
    const PluginId& id) const
{
    std::vector<HelpTopicId> topics;
    for (const auto& [topic, owner] : resolvedDeclaredHelpTopics()) {
        if (owner == id) { topics.push_back(topic); }
    }
    return topics;
}

std::map<HelpTopicId, std::optional<PluginId>>
ShowHelpUseCase::resolvedDeclaredHelpTopics() const
{
    std::map<HelpTopicId, std::optional<PluginId>> topics;
    for (const auto& declared : unresolvedDeclaredHelpTopics()) {
        if (auto resolved = resolvedHelpTopic(declared); !resolved.isEmpty()) {
            auto owner = siteOwner(resolved);
            topics.emplace(std::move(resolved), std::move(owner));
        }
    }
    return topics;
}

std::vector<HelpTopicId> ShowHelpUseCase::unresolvedDeclaredHelpTopics() const
{
    auto topics = m_config.declaredWidgetHelpTopics();
    for (const auto& page : m_registry.settingsPages()) {
        if (auto topic = page->helpTopicId(); !topic.isEmpty()) {
            topics.push_back(std::move(topic));
        }
    }
    for (const auto& source : m_helpTopicSources) {
        for (auto topic : source()) {
            if (!topic.isEmpty()) { topics.push_back(std::move(topic)); }
        }
    }
    for (const auto& plugin : m_plugins | std::views::values) {
        topics.insert(topics.end(), plugin.topics.begin(), plugin.topics.end());
    }
    return topics;
}

void ShowHelpUseCase::warnOnceIfUndeclared(const HelpTopicId& id) const
{
    if (id.isEmpty() || m_warnedUndeclaredTopics.contains(id)) { return; }

    const auto declared = unresolvedDeclaredHelpTopics();
    if (std::ranges::find(declared, id) != declared.end()) { return; }

    m_warnedUndeclaredTopics.insert(id);
    m_logger->warn(
        "Context Help resolved to the Help Topic '{}', which was never "
        "declared; declare it with ApplicationConfig::declareHelpTopic(), or "
        "a plugin's with PluginContext::declareHelpTopic(), so "
        "declaredHelpTopics() lists it",
        id.value().toStdString());
}
