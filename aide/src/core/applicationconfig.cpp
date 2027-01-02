#include <functional>
#include <map>
#include <set>
#include <utility>

#include <aide/applicationconfig.hpp>
#include <aide/logger/log_helper_macros.hpp>

using aide::ApplicationConfig;
using aide::PluginId;
using aide::PluginRules;

namespace
{
    // Only Tool Windows depend on an optional build component:
    // AIDE_ENABLE_TOOL_WINDOWS defines AIDE_HAS_TOOL_WINDOWS for AideCore.
#ifdef AIDE_HAS_TOOL_WINDOWS
    constexpr bool toolWindowsBuilt{true};
#else
    constexpr bool toolWindowsBuilt{false};
#endif

    // Plugins need a shared aIDE (ADR 0005): a shared AideCore is compiled with
    // AIDE_HAS_PLUGINS.
#ifdef AIDE_HAS_PLUGINS
    constexpr bool pluginsBuilt{true};
#else
    constexpr bool pluginsBuilt{false};
#endif

    bool isFeatureAvailable(ApplicationConfig::Feature feature)
    {
        using Feature = ApplicationConfig::Feature;
        switch (feature) {
        case Feature::ViewFullscreenAction:
        case Feature::ShowLogInFileManagerAction:
        case Feature::ReportBugAction:
        case Feature::Help:
        case Feature::PluginsSettingsPage:
            return true;
        case Feature::ToolWindows:
            return toolWindowsBuilt;
        case Feature::Plugins:
            return pluginsBuilt;
        }
        return true;
    }

    void warnUnavailable(ApplicationConfig::Feature feature)
    {
        using Feature = ApplicationConfig::Feature;
        switch (feature) {
        case Feature::ToolWindows:
            AIDE_LOG_WARN(
                "Ignoring request to enable the Tool Windows feature: aIDE "
                "was built without the Tool Windows component "
                "(AIDE_ENABLE_TOOL_WINDOWS)")
            return;
        case Feature::Plugins:
            AIDE_LOG_WARN(
                "Ignoring request to enable the Plugins feature: aIDE was "
                "built as static libraries, and plugins need shared ones "
                "(BUILD_SHARED_LIBS)")
            return;
        case Feature::ViewFullscreenAction:
        case Feature::ShowLogInFileManagerAction:
        case Feature::ReportBugAction:
        case Feature::Help:
        case Feature::PluginsSettingsPage:
            // Always available.
            return;
        }
    }
} // namespace

class ApplicationConfig::Impl
{
public:
    [[nodiscard]] bool isEnabled(Feature feature) const
    {
        if (!isFeatureAvailable(feature)) { return false; }
        if (const auto it = m_overrides.find(feature);
            it != m_overrides.end()) {
            return it->second;
        }
        return defaultFor(feature);
    }

    void setEnabled(Feature feature, bool enabled)
    {
        if (enabled && !isFeatureAvailable(feature)) {
            warnUnavailable(feature);
            return;
        }
        m_overrides[feature] = enabled;
    }

    void setUrlLauncher(UrlLauncherPtr launcher)
    {
        m_urlLauncher = std::move(launcher);
    }

    [[nodiscard]] UrlLauncherPtr urlLauncher() const { return m_urlLauncher; }

    void setHelpBaseUrl(const QUrl& baseUrl) { m_helpBaseUrl = baseUrl; }

    [[nodiscard]] QUrl helpBaseUrl() const { return m_helpBaseUrl; }

    void remapHelpTopic(const HelpTopicId& source, const HelpTopicId& target)
    {
        if (target.isEmpty()) {
            AIDE_LOG_WARN(
                "Ignoring remap of help topic '{}' onto an empty id: a remap "
                "only redirects a topic; use disableHelpTopic() to turn its "
                "help off",
                source.value().toStdString())
            return;
        }
        m_helpTopicRemaps[source] = target;
    }

    [[nodiscard]] HelpTopicId remappedHelpTopic(const HelpTopicId& id) const
    {
        if (const auto it = m_helpTopicRemaps.find(id);
            it != m_helpTopicRemaps.end()) {
            return it->second;
        }
        return id;
    }

    void disableHelpTopic(const HelpTopicId& id)
    {
        m_disabledHelpTopics.insert(id);
    }

    [[nodiscard]] bool isHelpTopicDisabled(const HelpTopicId& id) const
    {
        return m_disabledHelpTopics.contains(id);
    }

    void declareHelpTopic(const HelpTopicId& id)
    {
        if (!id.isEmpty()) { m_declaredHelpTopics.insert(id); }
    }

    [[nodiscard]] std::vector<HelpTopicId> declaredWidgetHelpTopics() const
    {
        return {m_declaredHelpTopics.begin(), m_declaredHelpTopics.end()};
    }

    AppearanceRegistrations& appearance() { return m_appearance; }

    [[nodiscard]] const AppearanceRegistrations& appearance() const
    {
        return m_appearance;
    }

    void addPluginLocation(const QString& path)
    {
        m_pluginLocations.append(path);
    }

    [[nodiscard]] const QStringList& pluginLocations() const
    {
        return m_pluginLocations;
    }

    void setPluginLocationsFromEnvironment(bool enabled)
    {
        m_pluginLocationsFromEnvironment = enabled;
    }

    [[nodiscard]] bool pluginLocationsFromEnvironment() const
    {
        return m_pluginLocationsFromEnvironment;
    }

    PluginRules& pluginRules() { return m_pluginRules; }

    [[nodiscard]] const PluginRules& pluginRules() const
    {
        return m_pluginRules;
    }

    void setPluginGroupDisplayName(const QString& group,
                                   const QString& displayName)
    {
        m_pluginGroupNames[group] = displayName;
    }

    [[nodiscard]] QString pluginGroupDisplayName(const QString& group) const
    {
        const auto it = m_pluginGroupNames.find(group);
        return it == m_pluginGroupNames.end() ? group : it->second;
    }

    void setPluginSdk(const PluginSdkInfo& sdk) { m_pluginSdk = sdk; }

    [[nodiscard]] const PluginSdkInfo& pluginSdk() const { return m_pluginSdk; }

    void setRestartFunction(std::function<void()> restart)
    {
        m_restartFunction = std::move(restart);
    }

    [[nodiscard]] const std::function<void()>& restartFunction() const
    {
        return m_restartFunction;
    }

    void setCrashRecoveryHandler(CrashRecoveryHandler handler)
    {
        m_crashRecoveryHandler = std::move(handler);
    }

    [[nodiscard]] const CrashRecoveryHandler& crashRecoveryHandler() const
    {
        return m_crashRecoveryHandler;
    }

    void setStartWithoutPlugins(bool enabled)
    {
        m_startWithoutPlugins = enabled;
    }

    [[nodiscard]] bool startWithoutPlugins() const
    {
        return m_startWithoutPlugins;
    }

private:
    // Single source of truth for per-feature defaults; a default-off entry
    // makes a feature opt-in without changing the public semantics.
    static bool defaultFor(Feature feature)
    {
        switch (feature) {
        case Feature::ViewFullscreenAction:
        case Feature::Help:
        case Feature::PluginsSettingsPage:
            return true;
        case Feature::ShowLogInFileManagerAction:
        case Feature::ReportBugAction:
        case Feature::ToolWindows:
        case Feature::Plugins:
            return false;
        }
        return true;
    }

    std::map<Feature, bool> m_overrides;
    UrlLauncherPtr m_urlLauncher;
    QUrl m_helpBaseUrl;
    std::map<HelpTopicId, HelpTopicId> m_helpTopicRemaps;
    std::set<HelpTopicId> m_disabledHelpTopics;
    std::set<HelpTopicId> m_declaredHelpTopics;
    AppearanceRegistrations m_appearance;
    QStringList m_pluginLocations;
    bool m_pluginLocationsFromEnvironment{true};
    PluginRules m_pluginRules;
    std::map<QString, QString> m_pluginGroupNames;
    PluginSdkInfo m_pluginSdk;
    std::function<void()> m_restartFunction;
    CrashRecoveryHandler m_crashRecoveryHandler;
    bool m_startWithoutPlugins{false};
};

ApplicationConfig::ApplicationConfig()
    : m_impl(std::make_unique<Impl>())
{}

ApplicationConfig::~ApplicationConfig() = default;

ApplicationConfig::ApplicationConfig(const ApplicationConfig& other)
    : m_impl(std::make_unique<Impl>(*other.m_impl))
{}

ApplicationConfig& ApplicationConfig::operator=(const ApplicationConfig& other)
{
    if (this != &other) { m_impl = std::make_unique<Impl>(*other.m_impl); }
    return *this;
}

ApplicationConfig::ApplicationConfig(ApplicationConfig&& other) noexcept =
    default;

ApplicationConfig& ApplicationConfig::operator=(
    ApplicationConfig&& other) noexcept = default;

ApplicationConfig& ApplicationConfig::setEnabled(Feature feature, bool enabled)
{
    m_impl->setEnabled(feature, enabled);
    return *this;
}

bool ApplicationConfig::isEnabled(Feature feature) const
{
    return m_impl->isEnabled(feature);
}

bool ApplicationConfig::isAvailable(Feature feature)
{
    return isFeatureAvailable(feature);
}

ApplicationConfig& ApplicationConfig::setUrlLauncher(UrlLauncherPtr launcher)
{
    m_impl->setUrlLauncher(std::move(launcher));
    return *this;
}

aide::UrlLauncherPtr ApplicationConfig::urlLauncher() const
{
    return m_impl->urlLauncher();
}

ApplicationConfig& ApplicationConfig::setHelpBaseUrl(const QUrl& baseUrl)
{
    m_impl->setHelpBaseUrl(baseUrl);
    return *this;
}

QUrl ApplicationConfig::helpBaseUrl() const
{
    return m_impl->helpBaseUrl();
}

ApplicationConfig& ApplicationConfig::remapHelpTopic(const HelpTopicId& source,
                                                     const HelpTopicId& target)
{
    m_impl->remapHelpTopic(source, target);
    return *this;
}

aide::HelpTopicId ApplicationConfig::remappedHelpTopic(
    const HelpTopicId& id) const
{
    return m_impl->remappedHelpTopic(id);
}

ApplicationConfig& ApplicationConfig::disableHelpTopic(const HelpTopicId& id)
{
    m_impl->disableHelpTopic(id);
    return *this;
}

bool ApplicationConfig::isHelpTopicDisabled(const HelpTopicId& id) const
{
    return m_impl->isHelpTopicDisabled(id);
}

ApplicationConfig& ApplicationConfig::declareHelpTopic(const HelpTopicId& id)
{
    m_impl->declareHelpTopic(id);
    return *this;
}

std::vector<aide::HelpTopicId> ApplicationConfig::declaredWidgetHelpTopics()
    const
{
    return m_impl->declaredWidgetHelpTopics();
}

ApplicationConfig& ApplicationConfig::defineToken(const QString& name,
                                                  const QColor& lightValue,
                                                  const QColor& darkValue)
{
    m_impl->appearance().clientTokens.push_back(
        {.name = name, .light = lightValue, .dark = darkValue});
    return *this;
}

ApplicationConfig& ApplicationConfig::addStyleSheet(const QString& qss)
{
    m_impl->appearance().styleSheets.append(qss);
    return *this;
}

ApplicationConfig& ApplicationConfig::registerTheme(Theme theme)
{
    m_impl->appearance().themes.push_back(std::move(theme));
    return *this;
}

const aide::AppearanceRegistrations&
ApplicationConfig::appearanceRegistrations() const
{
    return m_impl->appearance();
}

ApplicationConfig& ApplicationConfig::addPluginLocation(const QString& path)
{
    m_impl->addPluginLocation(path);
    return *this;
}

QStringList ApplicationConfig::pluginLocations() const
{
    return m_impl->pluginLocations();
}

ApplicationConfig& ApplicationConfig::setPluginLocationsFromEnvironment(
    bool enabled)
{
    m_impl->setPluginLocationsFromEnvironment(enabled);
    return *this;
}

bool ApplicationConfig::pluginLocationsFromEnvironment() const
{
    return m_impl->pluginLocationsFromEnvironment();
}

ApplicationConfig& ApplicationConfig::requirePlugin(const PluginId& id)
{
    m_impl->pluginRules().required.insert(id);
    return *this;
}

ApplicationConfig& ApplicationConfig::setCentralWidgetPlugin(const PluginId& id)
{
    m_impl->pluginRules().centralWidgetPlugin = id;
    return *this;
}

ApplicationConfig& ApplicationConfig::setPluginDisabledByDefault(
    const PluginId& id)
{
    m_impl->pluginRules().disabledByDefault.insert(id);
    return *this;
}

ApplicationConfig& ApplicationConfig::setPluginFilter(PluginFilter filter)
{
    m_impl->pluginRules().filter = std::move(filter);
    return *this;
}

const PluginRules& ApplicationConfig::pluginRules() const
{
    return m_impl->pluginRules();
}

ApplicationConfig& ApplicationConfig::setPluginGroupDisplayName(
    const QString& group, const QString& displayName)
{
    m_impl->setPluginGroupDisplayName(group, displayName);
    return *this;
}

QString ApplicationConfig::pluginGroupDisplayName(const QString& group) const
{
    return m_impl->pluginGroupDisplayName(group);
}

ApplicationConfig& ApplicationConfig::setPluginSdk(const PluginSdkInfo& sdk)
{
    m_impl->setPluginSdk(sdk);
    return *this;
}

aide::PluginSdkInfo ApplicationConfig::pluginSdk() const
{
    return m_impl->pluginSdk();
}

ApplicationConfig& ApplicationConfig::setRestartFunction(
    std::function<void()> restart)
{
    m_impl->setRestartFunction(std::move(restart));
    return *this;
}

std::function<void()> ApplicationConfig::restartFunction() const
{
    return m_impl->restartFunction();
}

ApplicationConfig& ApplicationConfig::setCrashRecoveryHandler(
    CrashRecoveryHandler handler)
{
    m_impl->setCrashRecoveryHandler(std::move(handler));
    return *this;
}

aide::CrashRecoveryHandler ApplicationConfig::crashRecoveryHandler() const
{
    return m_impl->crashRecoveryHandler();
}

ApplicationConfig& ApplicationConfig::setStartWithoutPlugins(bool enabled)
{
    m_impl->setStartWithoutPlugins(enabled);
    return *this;
}

bool ApplicationConfig::startWithoutPlugins() const
{
    return m_impl->startWithoutPlugins();
}
