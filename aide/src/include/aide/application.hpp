#ifndef AIDE_APPLICATION_HPP
#define AIDE_APPLICATION_HPP

#include <memory>
#include <vector>

#include <QApplication>

#include <aide/actionregistryinterface.hpp>
#include <aide/aideapplication_export.h>
#include <aide/builtintoolwindows.hpp>
#include <aide/helptopicid.hpp>
#include <aide/loggerinterface.hpp>
#include <aide/pluginid.hpp>

namespace aide
{
    class ApplicationBuilder;
    class ActionRegistry;
    class AideSettingsProvider;
    class AppearanceManager;
    class ApplicationConfig;
    class CloseCheckRegistryInterface;
    class NotificationManagerInterface;
    class PluginListInterface;
    class ServicePublisherInterface;
    class ToolWindowManagerInterface;
    struct PluginRecord;

    namespace gui
    {
        class MainWindow;
        class TranslatorInterface;
    } // namespace gui

    namespace core
    {
        class MainWindowInterface;
        class SettingsPageRegistry;
    } // namespace core

    /**
     * @brief The aide::Application class manages the GUI application
     *
     * This class is derived from QApplication and is the main entry point
     * of the library. Therefore it can be used in the same way as a normal
     * QApplication
     *
     * It creates and manages the main window and main settings.
     *
     */
    class AIDEAPPLICATION_EXPORT Application : public QApplication
    {
    public:
        // NOLINTNEXTLINE
        explicit Application(int& argc, char* argv[]);

        // NOLINTNEXTLINE
        Application(int& argc, char* argv[], const ApplicationConfig& config);

        [[nodiscard]] static aide::LoggerPtr logger();

        [[nodiscard]] static aide::LoggerPtr logger(
            const std::string& loggerName);

        static void disableLoggingToConsole();

        [[nodiscard]] std::shared_ptr<core::MainWindowInterface> mainWindow()
            const;

        [[nodiscard]] std::shared_ptr<gui::TranslatorInterface> translator()
            const;

        [[nodiscard]] std::shared_ptr<AideSettingsProvider> settingsProvider()
            const;

        [[nodiscard]] ActionRegistryInterfacePtr actionRegistry() const;

        [[nodiscard]] NotificationManagerInterface& notificationManager() const;

        [[nodiscard]] core::SettingsPageRegistry& settingsPageRegistry() const;

        [[nodiscard]] AppearanceManager& appearanceManager() const;

        [[nodiscard]] const ApplicationConfig& config() const;

        /**
         * @brief The Tool Window Manager, through which Tool Windows are
         * registered. Refuses every registration unless
         * ApplicationConfig::Feature::ToolWindows is on.
         */
        [[nodiscard]] ToolWindowManagerInterface& toolWindowManager() const;

        /**
         * @brief Registers and unregisters Close Checks, which run when the
         * user closes the main window or quits the application, and can keep
         * it open.
         *
         * They run in registration order, after those of the Plugins. An
         * empty Close Check or an unknown handle is logged as a warning.
         */
        [[nodiscard]] CloseCheckRegistryInterface& closeCheckRegistry() const;

        /**
         * @brief Registers aIDE's built-in Notifications Tool Window, which
         * shows the notification log: the Notification view that
         * mainWindow()->notificationLogView() returns. The Tool Window's
         * options menu offers the view's "Notification Settings…" action.
         *
         * Its Tool Window ID is notificationsToolWindowId() and its Help
         * Topic notificationsToolWindowHelpTopic(). Unless @p options say
         * otherwise it lives at Right, Primary, is initially hidden and has
         * no shortcut. Its content is destroyed when it is unregistered;
         * enabling it again then creates a new Notification view, which
         * notificationLogView() returns from then on.
         *
         * @return false, registering nothing, when Tool Windows are off
         *         (ApplicationConfig::Feature::ToolWindows) or it is already
         *         registered.
         */
        // Clients that turn Tool Windows on may ignore the result.
        // NOLINTNEXTLINE(modernize-use-nodiscard)
        bool enableNotificationsToolWindow(
            const BuiltInToolWindowOptions& options = {}) const;

        /**
         * @brief Registers aIDE's built-in Log Tool Window, which shows the
         * records of core::LoggerFactory::logSink(): those buffered since
         * startup, then new ones as they are logged, with a level filter and
         * auto-scroll.
         *
         * Its Tool Window ID is logToolWindowId() and its Help Topic
         * logToolWindowHelpTopic(). Unless @p options say otherwise it lives
         * at Bottom, Primary, is initially hidden and has no shortcut.
         *
         * @return false, registering nothing, when Tool Windows are off
         *         (ApplicationConfig::Feature::ToolWindows) or it is already
         *         registered.
         */
        // Clients that turn Tool Windows on may ignore the result.
        // NOLINTNEXTLINE(modernize-use-nodiscard)
        bool enableLogToolWindow(
            const BuiltInToolWindowOptions& options = {}) const;

        /**
         * @brief Loads and starts the Plugins found in the Install Locations
         * (ApplicationConfig::addPluginLocation()).
         *
         * Call it once, before exec(); a warning is logged if the event loop
         * runs without it. The Plugins were found when the Application was
         * constructed; none of their code runs before this call. A Plugin
         * that can't be loaded or started is logged with the reason, and the
         * others carry on; one notification tells the user about all of them.
         * Plugins the user or the client disabled don't start. The Plugins
         * stop when the application quits, or when the Application is
         * destroyed if the event loop never ran.
         *
         * Does nothing unless ApplicationConfig::Feature::Plugins is on.
         *
         * @return the Required Plugins (ApplicationConfig::requirePlugin())
         *         that aren't running, each with the reason; the client
         *         decides whether it can go on without them. Empty with
         *         Feature::Plugins off, also if it isn't available. Include
         *         the header of PluginRecord to use it.
         */
        [[nodiscard]] std::vector<PluginRecord> startPlugins();

        /**
         * @brief Publishes the client's Services, which Plugins find through
         * PluginContext::services().
         *
         * Publish them before startPlugins(); later ones are refused and
         * logged as errors, as are IDs with the reserved prefix `aide.`. The
         * client keeps owning the objects, which must live until the Plugins
         * have stopped: until the application quit or the Application was
         * destroyed. GUI thread only. Include the header of
         * ServicePublisherInterface to use it.
         */
        [[nodiscard]] ServicePublisherInterface& services() const;

        /**
         * @brief The Plugins with their Plugin States, and a signal for
         * changes. Empty unless ApplicationConfig::Feature::Plugins is on.
         *
         * Filled when the Application is constructed: Plugins are searched
         * only then.
         */
        [[nodiscard]] const PluginListInterface& plugins() const;

        /**
         * @brief Opens the Help Page of a Help Topic in the browser.
         *
         * The topic resolves to `<Help Base URL>/<topic-id>/` after any
         * remap from the ApplicationConfig, and is opened through the
         * config's UrlLauncherInterface (the OS launcher if none was set).
         * After the remap, a topic `<Plugin ID>/<rest>` of a running Plugin
         * with a "helpBaseUrl" in its plugin.json opens on
         * `<helpBaseUrl>/<rest>/` instead.
         * @return false, launching nothing, when isHelpAvailable() is false;
         *         otherwise whether the launcher reported success.
         */
        bool showHelp(const HelpTopicId& id);

        /**
         * @brief Whether showHelp() would open a page for @p id.
         * @return true when Feature::Help is enabled, the topic is non-empty
         *         and not disabled, and the site it opens on is known: the
         *         Help Base URL, or a running Plugin's own help site.
         */
        [[nodiscard]] bool isHelpAvailable(const HelpTopicId& id) const;

        /**
         * @brief Opens Help Contents, the page at the Help Base URL itself.
         * @return false, launching nothing, when Feature::Help is disabled
         *         or no Help Base URL is set (Plugins' help sites don't
         *         count); otherwise whether the launcher reported success.
         */
        bool showHelpContents();

        /**
         * @brief Every Help Topic the application can open, so a test can
         * check each one has a Help Page.
         *
         * Collects the registered settings pages' and Tool Windows' topics,
         * those declared with ApplicationConfig::declareHelpTopic() and
         * those the running Plugins declared with
         * PluginContext::declareHelpTopic(), drops disabled ones (checked
         * against the declared ID), applies remaps one step, and returns
         * those that open on the client's help site, sorted and
         * de-duplicated: with the topics of Plugins without a
         * "helpBaseUrl" and Plugin topics remapped onto the client's site.
         * Independent of whether help is active (Feature::Help or a Help
         * Base URL).
         */
        [[nodiscard]] std::vector<HelpTopicId> declaredHelpTopics() const;

        /**
         * @brief The topics of declaredHelpTopics() that open on the help
         * site of the running Plugin @p id instead, so the Plugin's tests
         * can check each one has a Help Page.
         *
         * Full IDs after the remap, `<Plugin ID>/<rest>`, whose Help Page is
         * `<helpBaseUrl>/<rest>/`. Empty if the Plugin isn't running or has
         * no "helpBaseUrl".
         */
        [[nodiscard]] std::vector<HelpTopicId> declaredHelpTopics(
            const PluginId& id) const;

    private:
        static bool isOrganizationNameSet();

        std::shared_ptr<aide::ApplicationBuilder> m_appBuilder;
    };
} // namespace aide
#endif // AIDE_APPLICATION_HPP