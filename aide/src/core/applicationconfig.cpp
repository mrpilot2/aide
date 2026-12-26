#include <map>
#include <set>
#include <utility>

#include <aide/applicationconfig.hpp>
#include <aide/logger/log_helper_macros.hpp>
#include <string_view>

using aide::ApplicationConfig;

namespace
{
    // Tool Windows and the crash handler are optional build components:
    // AIDE_ENABLE_TOOL_WINDOWS defines AIDE_HAS_TOOL_WINDOWS for AideCore, and
    // AIDE_ENABLE_CRASH_HANDLER defines AIDE_HAS_CRASH_HANDLER.
#ifdef AIDE_HAS_TOOL_WINDOWS
    constexpr bool toolWindowsBuilt{true};
#else
    constexpr bool toolWindowsBuilt{false};
#endif

#ifdef AIDE_HAS_CRASH_HANDLER
    constexpr bool crashHandlerBuilt{true};
#else
    constexpr bool crashHandlerBuilt{false};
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
            return true;
        case Feature::ToolWindows:
            return toolWindowsBuilt;
        case Feature::Plugins:
            return pluginsBuilt;
        case Feature::CrashHandler:
            return crashHandlerBuilt;
        }
        return true;
    }

    /// Empty for the features that are always available.
    std::string_view reasonUnavailable(ApplicationConfig::Feature feature)
    {
        using Feature = ApplicationConfig::Feature;
        switch (feature) {
        case Feature::ToolWindows:
            return "the Tool Windows feature: aIDE was built without the Tool "
                   "Windows component (AIDE_ENABLE_TOOL_WINDOWS)";
        case Feature::Plugins:
            return "the Plugins feature: aIDE was built as static libraries, "
                   "and plugins need shared ones (BUILD_SHARED_LIBS)";
        case Feature::CrashHandler:
            return "the crash handler: aIDE was built without the crash "
                   "handler component (AIDE_ENABLE_CRASH_HANDLER)";
        case Feature::ViewFullscreenAction:
        case Feature::ShowLogInFileManagerAction:
        case Feature::ReportBugAction:
        case Feature::Help:
            return {};
        }
        return {};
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
            if (LoggerMacros::getLogger(AIDE_DEFAULT_MACRO_LOGGER) == nullptr) {
                m_unloggedRequests.insert(feature);
            } else {
                logIgnoredRequest(feature);
            }
            return;
        }
        m_unloggedRequests.erase(feature);
        m_overrides[feature] = enabled;
    }

    void logIgnoredRequests() const
    {
        for (const auto feature : m_unloggedRequests) {
            logIgnoredRequest(feature);
        }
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

    void setPluginSdk(const PluginSdkInfo& sdk) { m_pluginSdk = sdk; }

    [[nodiscard]] const PluginSdkInfo& pluginSdk() const { return m_pluginSdk; }

private:
    // Single source of truth for per-feature defaults; a default-off entry
    // makes a feature opt-in without changing the public semantics.
    static bool defaultFor(Feature feature)
    {
        switch (feature) {
        case Feature::ViewFullscreenAction:
        case Feature::Help:
            return true;
        case Feature::ShowLogInFileManagerAction:
        case Feature::ReportBugAction:
        case Feature::ToolWindows:
        case Feature::Plugins:
        case Feature::CrashHandler:
            return false;
        }
        return true;
    }

    static void logIgnoredRequest(Feature feature){
        AIDE_LOG_WARN("Ignoring request to enable {}",
                      reasonUnavailable(feature))}

    std::map<Feature, bool> m_overrides;
    std::set<Feature> m_unloggedRequests;
    UrlLauncherPtr m_urlLauncher;
    QUrl m_helpBaseUrl;
    std::map<HelpTopicId, HelpTopicId> m_helpTopicRemaps;
    std::set<HelpTopicId> m_disabledHelpTopics;
    std::set<HelpTopicId> m_declaredHelpTopics;
    AppearanceRegistrations m_appearance;
    QStringList m_pluginLocations;
    PluginSdkInfo m_pluginSdk;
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

void ApplicationConfig::logIgnoredRequests() const
{
    m_impl->logIgnoredRequests();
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

ApplicationConfig& ApplicationConfig::setPluginSdk(const PluginSdkInfo& sdk)
{
    m_impl->setPluginSdk(sdk);
    return *this;
}

aide::PluginSdkInfo ApplicationConfig::pluginSdk() const
{
    return m_impl->pluginSdk();
}
