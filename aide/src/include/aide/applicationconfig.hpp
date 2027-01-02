
#ifndef AIDE_APPLICATION_CONFIG_HPP
#define AIDE_APPLICATION_CONFIG_HPP

#include <functional>
#include <memory>
#include <vector>

#include <QStringList>
#include <QUrl>

#include <aide/aidecore_export.h>
#include <aide/appearanceregistrations.hpp>
#include <aide/crashsuspect.hpp>
#include <aide/helptopicid.hpp>
#include <aide/pluginid.hpp>
#include <aide/pluginrules.hpp>
#include <aide/pluginsdkinfo.hpp>
#include <aide/theme.hpp>
#include <aide/urllauncherinterface.hpp>

namespace aide
{
    /**
     * @brief Consumer-facing set of built-in feature toggles for aIDE.
     *
     * A client fills in an ApplicationConfig programmatically and hands it to
     * the aide::Application at construction time to declare which built-in
     * features the application uses. Every feature defaults to enabled, so a
     * zero-configuration application behaves exactly like today's aIDE - with
     * four documented exceptions. ShowLogInFileManagerAction and
     * ReportBugAction default to disabled since they are only appropriate
     * for developer-facing consumer applications and would otherwise expose
     * concepts (the log file, aIDE's own issue tracker) that end users of
     * most aIDE-based applications have no reason to know about. ToolWindows
     * defaults to disabled so existing applications keep their main window
     * unchanged, and it can only be enabled when aIDE was built with the
     * Tool Windows component (see isAvailable()). Plugins defaults to disabled
     * because loading third-party code is the client's decision, and it can
     * only be enabled when aIDE is built as shared libraries.
     *
     * The type is an ordinary copyable value with a private implementation
     * (pImpl) so its binary layout stays stable as new toggles are added:
     * growing the configuration is an additive enum value plus a default-table
     * entry, never a public layout change. Copies deep-copy their overrides, so
     * a copy can be modified without affecting the original.
     */
    class AIDECORE_EXPORT ApplicationConfig
    {
    public:
        /**
         * @brief Built-in features that a consumer can switch on or off.
         *
         * New features are appended as additional enum values; each also gets a
         * default-table entry in the implementation.
         */
        enum class Feature
        {
            /// Checkable View → Full Screen action bound to F11.
            ViewFullscreenAction,

            /// Help → "Show Log in <File Manager>" action. Defaults to
            /// disabled, unlike most other features in this enum.
            ShowLogInFileManagerAction,

            /// Help → "Report Bug in aIDE" action. Defaults to disabled,
            /// unlike most other features in this enum.
            ReportBugAction,

            /// The web-based help system. Help is only active when this is
            /// enabled *and* a Help Base URL is set (see setHelpBaseUrl()).
            Help,

            /// Tool Windows: the main window hosts a docking area around the
            /// central widget. Defaults to disabled, and stays disabled unless
            /// aIDE was built with the Tool Windows component
            /// (AIDE_ENABLE_TOOL_WINDOWS, see isAvailable()).
            ToolWindows,

            /// Plugins: Application::startPlugins() loads and starts the
            /// Plugins found in the Install Locations (addPluginLocation())
            /// that were built with the Plugin SDK (setPluginSdk()).
            /// Defaults to disabled, and stays disabled unless aIDE is built
            /// as shared libraries (see isAvailable()).
            Plugins,

            /// The built-in Plugins page of the Settings dialog, which lists
            /// every Plugin with its Plugin State. Defaults to enabled; only
            /// takes effect together with Feature::Plugins.
            PluginsSettingsPage,
        };

        /**
         * @brief Whether this aIDE build provides @p feature at all.
         *
         * Two features depend on the build: Feature::ToolWindows is
         * available when aIDE was built with the Tool Windows component,
         * Feature::Plugins when aIDE was built as shared libraries. Enabling
         * an unavailable feature logs a warning and leaves it disabled.
         */
        [[nodiscard]] static bool isAvailable(Feature feature);

        ApplicationConfig();
        ~ApplicationConfig();

        ApplicationConfig(const ApplicationConfig& other);
        ApplicationConfig& operator=(const ApplicationConfig& other);
        ApplicationConfig(ApplicationConfig&& other) noexcept;
        ApplicationConfig& operator=(ApplicationConfig&& other) noexcept;

        /**
         * @brief Enables or disables a feature.
         *
         * Enabling a feature this build does not provide (see isAvailable())
         * logs a warning and has no effect.
         * @return *this, so calls can be chained fluently.
         */
        ApplicationConfig& setEnabled(Feature feature, bool enabled);

        /**
         * @brief Whether a feature is enabled.
         * @return false if this build does not provide the feature,
         *         otherwise the consumer's override if one was set, otherwise
         *         the feature's built-in default.
         */
        [[nodiscard]] bool isEnabled(Feature feature) const;

        /**
         * @brief Substitutes a consumer-supplied launcher for the one
         * used to open URLs (e.g. by the "Report Bug in aIDE" action),
         * instead of the default OS-backed launcher.
         * @return *this, so calls can be chained fluently.
         */
        ApplicationConfig& setUrlLauncher(UrlLauncherPtr launcher);

        /**
         * @brief The consumer-supplied URL launcher override, if any.
         * @return the overriding launcher, or nullptr if none was set - in
         *         which case the caller should fall back to the default
         *         OS-backed launcher.
         */
        [[nodiscard]] UrlLauncherPtr urlLauncher() const;

        /**
         * @brief Sets the Help Base URL, the root of the client's web help.
         *
         * A Help Topic resolves to `<base>/<topic-id>/`; a missing trailing
         * slash on the base is added. Without a base URL help stays inactive
         * even when Feature::Help is enabled.
         * @return *this, so calls can be chained fluently.
         */
        ApplicationConfig& setHelpBaseUrl(const QUrl& baseUrl);

        /**
         * @brief The Help Base URL, or an empty QUrl if none was set.
         */
        [[nodiscard]] QUrl helpBaseUrl() const;

        /**
         * @brief Sends the Help Topic @p source to the location of @p target.
         *
         * Remaps apply one step only (`a→b`, `b→c` sends `a` to `b`), and
         * the last registration for @p source wins. Remapping onto a disabled
         * topic does not disable @p source. An empty @p target is ignored
         * with a logged warning (@p source keeps its declared ID); to turn
         * a topic's help off, use disableHelpTopic().
         * @return *this, so calls can be chained fluently.
         */
        ApplicationConfig& remapHelpTopic(const HelpTopicId& source,
                                          const HelpTopicId& target);

        /**
         * @brief Where the Help Topic @p id resolves to after remapping.
         * @return the remap target if @p id was remapped, otherwise @p id.
         */
        [[nodiscard]] HelpTopicId remappedHelpTopic(
            const HelpTopicId& id) const;

        /**
         * @brief Turns off help for the Help Topic @p id.
         *
         * Checked against the declared ID, before any remap.
         * @return *this, so calls can be chained fluently.
         */
        ApplicationConfig& disableHelpTopic(const HelpTopicId& id);

        /**
         * @brief Whether disableHelpTopic() was called for @p id.
         */
        [[nodiscard]] bool isHelpTopicDisabled(const HelpTopicId& id) const;

        /**
         * @brief Declares the widget Help Topic @p id up front.
         *
         * Settings pages declare their topics themselves; widget topics set
         * with aide::setHelpTopic() are only known once the widget exists.
         * Declaring them here lets Application::declaredHelpTopics() list
         * them even when the widgets are created lazily. Declaring an empty
         * ID or the same ID twice has no further effect.
         * @return *this, so calls can be chained fluently.
         */
        ApplicationConfig& declareHelpTopic(const HelpTopicId& id);

        /**
         * @brief The widget Help Topics passed to declareHelpTopic(), sorted,
         * as declared: before any disable or remap.
         */
        [[nodiscard]] std::vector<HelpTopicId> declaredWidgetHelpTopics() const;

        /**
         * @brief Defines the Client Token @p name with one value per Color
         * Scheme, in effect from the first apply at startup.
         *
         * Same rules as AppearanceManager::defineToken(); a colliding or
         * duplicate name logs a warning when the Application is built.
         * @return *this, so calls can be chained fluently.
         */
        ApplicationConfig& defineToken(const QString& name,
                                       const QColor& lightValue,
                                       const QColor& darkValue);

        /**
         * @brief Appends the client QSS @p qss after aIDE's style sheet, in
         * effect from the first apply at startup.
         *
         * Same rules as AppearanceManager::addStyleSheet().
         * @return *this, so calls can be chained fluently.
         */
        ApplicationConfig& addStyleSheet(const QString& qss);

        /**
         * @brief Registers the Theme @p theme before the first apply, so a
         * persisted choice of it is restored at startup without first
         * applying another Theme.
         *
         * Same rules as AppearanceManager::registerTheme().
         * @return *this, so calls can be chained fluently.
         */
        ApplicationConfig& registerTheme(Theme theme);

        /**
         * @brief Everything passed to defineToken(), addStyleSheet() and
         * registerTheme(), in registration order.
         */
        [[nodiscard]] const AppearanceRegistrations& appearanceRegistrations()
            const;

        /**
         * @brief Adds an Install Location: a folder in which aIDE looks for
         * Plugins, one folder per Plugin directly inside it.
         *
         * @p path is absolute or relative to the application's folder
         * (QCoreApplication::applicationDirPath()). A folder that doesn't
         * exist is skipped. There is no default Install Location. Only used
         * with Feature::Plugins on.
         * @return *this, so calls can be chained fluently.
         */
        ApplicationConfig& addPluginLocation(const QString& path);

        /**
         * @brief The paths passed to addPluginLocation(), in that order.
         */
        [[nodiscard]] QStringList pluginLocations() const;

        /**
         * @brief Whether the environment variable AIDE_PLUGIN_LOCATIONS adds
         * Install Locations before those passed to addPluginLocation(); on by
         * default.
         *
         * It holds paths like those addPluginLocation() takes, separated like
         * the ones in PATH. Each one is logged.
         * @return *this, so calls can be chained fluently.
         */
        ApplicationConfig& setPluginLocationsFromEnvironment(bool enabled);

        /**
         * @brief What was passed to setPluginLocationsFromEnvironment(); true
         * by default.
         */
        [[nodiscard]] bool pluginLocationsFromEnvironment() const;

        /**
         * @brief Makes the Plugin @p id a Required Plugin: it runs whatever
         * the user's Enabled Choice is, and the user can't disable it.
         *
         * Wins over setPluginDisabledByDefault(). Application::startPlugins()
         * returns the Required Plugins that aren't running. A malformed ID is
         * ignored; the Application logs a warning.
         * @return *this, so calls can be chained fluently.
         */
        ApplicationConfig& requirePlugin(const PluginId& id);

        /**
         * @brief Makes the Plugin @p id the Central Widget Plugin: it can set
         * the main window's central widget, through
         * PluginContext::setCentralWidget(), and is a Required Plugin
         * (requirePlugin()). Only one Plugin can: a later call names another
         * one.
         *
         * For applications built from Plugins, one of which makes the main
         * window's content. aIDE shows the client's central widget again
         * whenever the Plugin stops. A malformed ID is ignored; the
         * Application logs a warning.
         * @return *this, so calls can be chained fluently.
         */
        ApplicationConfig& setCentralWidgetPlugin(const PluginId& id);

        /**
         * @brief Makes the Plugin @p id run only once the user has enabled
         * it. Other Plugins run until the user disables them.
         *
         * A malformed ID is ignored; the Application logs a warning.
         * @return *this, so calls can be chained fluently.
         */
        ApplicationConfig& setPluginDisabledByDefault(const PluginId& id);

        /**
         * @brief Sets a function that can refuse Plugins.
         *
         * It is called while the Application is constructed, for each Plugin
         * that is valid and compatible, before any of its code runs. If it
         * returns a reason, the Plugin is incompatible with that reason. It
         * can't refuse a Required Plugin: that is logged as an error and
         * ignored.
         * @return *this, so calls can be chained fluently.
         */
        ApplicationConfig& setPluginFilter(PluginFilter filter);

        /**
         * @brief Everything passed to requirePlugin(),
         * setCentralWidgetPlugin(), setPluginDisabledByDefault() and
         * setPluginFilter().
         */
        [[nodiscard]] const PluginRules& pluginRules() const;

        /**
         * @brief Sets the name shown for the Plugin Group @p group.
         * @param group as Plugin authors write it in their descriptors, in
         * English.
         * @param displayName in the application's language.
         * @return *this, so calls can be chained fluently.
         */
        ApplicationConfig& setPluginGroupDisplayName(
            const QString& group, const QString& displayName);

        /**
         * @brief The name to show for the Plugin Group @p group: what was
         * passed to setPluginGroupDisplayName(), or else @p group itself.
         */
        [[nodiscard]] QString pluginGroupDisplayName(
            const QString& group) const;

        /**
         * @brief Sets the Plugin SDK that Plugins must have been built with.
         *
         * Pass what the function generated by aide_add_plugin_sdk() returns.
         * A Plugin built for another application ID or Plugin API Version is
         * incompatible and doesn't run. With Feature::Plugins on and no
         * Plugin SDK set, no Plugin runs and an error is logged.
         * @return *this, so calls can be chained fluently.
         */
        ApplicationConfig& setPluginSdk(const PluginSdkInfo& sdk);

        /**
         * @brief What was passed to setPluginSdk(); empty texts by default.
         */
        [[nodiscard]] PluginSdkInfo pluginSdk() const;

        /**
         * @brief Sets a function that restarts the application, e.g. by
         * starting a new process and quitting this one.
         *
         * aIDE never restarts the application itself. With a restart function,
         * the Plugins settings page offers "Restart Now" when a changed
         * Enabled Choice takes effect only after a restart; without one, it
         * only asks the user to restart.
         * @return *this, so calls can be chained fluently.
         */
        ApplicationConfig& setRestartFunction(std::function<void()> restart);

        /**
         * @brief What was passed to setRestartFunction(); empty by default.
         */
        [[nodiscard]] std::function<void()> restartFunction() const;

        /**
         * @brief Sets a function that decides about the Crash Suspects instead
         * of aIDE's crash recovery dialog.
         *
         * When a Plugin crashed the application while aIDE ran its code,
         * Application::startPlugins() calls it with every Crash Suspect before
         * it loads any Plugin, and applies the decisions it returns (see
         * CrashRecoveryHandler). Without one, aIDE asks the user in a dialog.
         * @return *this, so calls can be chained fluently.
         */
        ApplicationConfig& setCrashRecoveryHandler(
            CrashRecoveryHandler handler);

        /**
         * @brief What was passed to setCrashRecoveryHandler(); empty by
         * default.
         */
        [[nodiscard]] CrashRecoveryHandler crashRecoveryHandler() const;

        /**
         * @brief Starts no Plugin in this session, Required Plugins included
         * (Start Without Plugins), for example for a "--no-plugins" option of
         * the client. The environment variable AIDE_DISABLE_PLUGINS=1 does the
         * same, whatever is set here.
         *
         * Application::startPlugins() then returns every Required Plugin as
         * "Not running — Started without plugins". No Enabled Choice changes,
         * no crash recovery question is asked, and the Plugins settings page
         * says that changes take effect after a restart. aIDE reads no
         * command-line arguments itself.
         * @return *this, so calls can be chained fluently.
         */
        ApplicationConfig& setStartWithoutPlugins(bool enabled);

        /**
         * @brief What was passed to setStartWithoutPlugins(); false by default.
         * Ignores AIDE_DISABLE_PLUGINS.
         */
        [[nodiscard]] bool startWithoutPlugins() const;

    private:
        class Impl;
        std::unique_ptr<Impl> m_impl;
    };
} // namespace aide

#endif // AIDE_APPLICATION_CONFIG_HPP
