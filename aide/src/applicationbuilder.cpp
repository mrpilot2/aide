#include "applicationbuilder.hpp"

#include <utility>

#include <QCoreApplication>
#include <QGuiApplication>

#include <aide/logger/loggerfactory.hpp>
#include <settings/keymap/keymappage.hpp>

#include "core/platform/urllauncherresolver.hpp"
#include "core/plugins/buildvalues.hpp"
#include "core/plugins/enabledchoices.hpp"
#include "core/plugins/installlocations.hpp"
#include "gui/logtoolwindow.hpp"
#include "gui/notificationstoolwindow.hpp"
#include "gui/settings/appearancepage.hpp"
#include "gui/settings/notifications/notificationssettingspage.hpp"
#include "gui/settings/plugins/pluginssettingspage.hpp"
#include "gui/trackedbanners.hpp"

using aide::ApplicationBuilder;
using aide::LoggerPtr;
using aide::core::KeymapPage;
using aide::core::UrlLauncherResolver;
using aide::gui::KeymapPageWidget;
using aide::gui::MainWindow;
using aide::gui::MainWindowController;
using aide::gui::SettingsDialog;
using aide::gui::SettingsDialogController;

namespace
{
    QStringList installLocations(const aide::ApplicationConfig& config,
                                 const aide::LoggerInterface& logger)
    {
        return aide::core::findInstallLocations(
            {.environment       = config.pluginLocationsFromEnvironment()
                                      ? qEnvironmentVariable("AIDE_PLUGIN_LOCATIONS")
                                      : QString{},
             .client            = config.pluginLocations(),
             .applicationFolder = QCoreApplication::applicationDirPath()},
            logger);
    }
} // namespace

ApplicationBuilder::ApplicationBuilder(ApplicationConfig config)
    : m_config(std::move(config))
    , m_urlLauncher(UrlLauncherResolver::resolve(m_config))
    , m_showHelpUseCase(m_config, m_urlLauncher, m_logger,
                        m_settingsPageRegistry)
    , m_settingsProvider(std::make_shared<AideSettingsProvider>())
    , m_actionRegistry{std::make_shared<ActionRegistry>(
          *(AideSettingsProvider::versionableSettings()), m_logger)}
    , m_notificationManager{std::make_shared<NotificationManager>(
          *(AideSettingsProvider::versionableSettings()))}
    , m_mainWindow(new MainWindow(m_logger, m_config, nullptr))
    , m_notificationBalloonHost(std::make_unique<gui::NotificationBalloonHost>(
          *m_notificationManager,
          *(AideSettingsProvider::versionableSettings()), m_mainWindow.get()))
    , m_settingsDialog(std::make_shared<SettingsDialog>(m_mainWindow.get()))
    , m_closeCheckRegistry(m_logger)
    , m_serviceRegistry(m_logger)
    , m_applicationClose(m_mainWindow,
                         *(AideSettingsProvider::versionableSettings()),
                         m_closeCheckRegistry)
    , m_toolWindowManager(
          m_actionRegistry, m_logger, m_mainWindow->toolWindowView(),
          *(AideSettingsProvider::unversionableSettings()), m_showHelpUseCase)
    , m_mainWindowGeometryAndState(
          m_mainWindow, *(AideSettingsProvider::unversionableSettings()))
    , m_toolWindowAppearance{m_mainWindow->toolWindowView() == nullptr
                                 ? nullptr
                                 : std::make_unique<
                                       core::ToolWindowAppearanceSettings>(
                                       *m_mainWindow->toolWindowView(),
                                       *(AideSettingsProvider::
                                             versionableSettings()))}
    , m_showSettingsDialog(m_settingsDialog, m_settingsPageRegistry,
                           *(AideSettingsProvider::unversionableSettings()),
                           m_logger, &m_showHelpUseCase, m_actionRegistry)
    , m_settingsDialogController(
          std::make_shared<SettingsDialogController>(m_showSettingsDialog))
    , m_mainController(std::make_shared<MainWindowController>(
          m_mainWindow, m_applicationClose, m_mainWindowGeometryAndState,
          m_showSettingsDialog, m_urlLauncher, m_showHelpUseCase))
    , m_keyMapPageWidget{std::make_unique<KeymapPageWidget>(
          m_settingsDialog.get())}
    , m_keyMapPage(std::make_shared<KeymapPage>(m_actionRegistry,
                                                m_keyMapPageWidget.get()))
    , m_keymapPageController(std::make_shared<gui::KeyMapPageWidgetController>(
          m_keyMapPage->getTreeModel(), m_keyMapPage->keyMapWidget()))
{
    m_mainWindow->setMainWindowController(m_mainController, m_actionRegistry);
    // After setMainWindowController(), which creates the Window menu.
    if (m_mainWindow->toolWindowView() != nullptr) {
        m_toolWindowCommands = std::make_unique<core::ToolWindowCommands>(
            m_actionRegistry, m_toolWindowManager);
        m_layoutNameDialog = std::make_unique<gui::ToolWindowLayoutNameDialog>(
            m_mainWindow.get());
        m_toolWindowLayoutCommands =
            std::make_unique<core::ToolWindowLayoutCommands>(
                m_actionRegistry, m_toolWindowManager, *m_layoutNameDialog);
    }
    m_mainWindow->createNotificationLogView(
        *m_notificationManager, *(AideSettingsProvider::versionableSettings()));
    m_settingsDialog->setController(m_settingsDialogController);
    m_showHelpUseCase.addHelpTopicSource(
        [this] { return m_toolWindowManager.helpTopics(); });

    m_mainWindowGeometryAndState.restoreGeometryAndState();

    if (auto* widget =
            dynamic_cast<KeymapPageWidget*>(m_keyMapPage->keyMapWidget());
        widget != nullptr) {
        widget->setController(m_keymapPageController);
    }

    m_settingsPageRegistry.addPage(std::make_shared<gui::AppearancePage>(
        m_appearanceManager, m_toolWindowAppearance.get()));
    m_settingsPageRegistry.addPage(m_keyMapPage);
    m_settingsPageRegistry.addPage(
        std::make_shared<gui::NotificationsSettingsPage>(
            *m_notificationManager,
            *(AideSettingsProvider::versionableSettings())));

    QObject::connect(&m_appearanceManager,
                     &aide::AppearanceManager::appearanceChanged,
                     m_mainWindow.get(), &gui::MainWindow::refreshIcons);

    QObject::connect(m_notificationManager.get(),
                     &aide::NotificationManager::notificationPosted,
                     m_notificationBalloonHost.get(),
                     &gui::NotificationBalloonHost::onNotificationPosted);
    QObject::connect(m_notificationManager.get(),
                     &aide::NotificationManager::groupRemoved,
                     m_notificationBalloonHost.get(),
                     &gui::NotificationBalloonHost::onGroupRemoved);

    if (m_config.isEnabled(ApplicationConfig::Feature::Plugins)) {
        m_pluginManager = std::make_unique<core::PluginManager>(
            m_pluginLoader, installLocations(m_config, *m_logger),
            core::RunningApplication{
                .displayName = QGuiApplication::applicationDisplayName(),
                .sdk         = m_config.pluginSdk(),
                .buildValues = core::aideBuildValues()},
            m_config.pluginRules(),
            core::EnabledChoices{
                *(AideSettingsProvider::versionableSettings())},
            core::PluginContextResources{
                .actionRegistry    = *m_actionRegistry,
                .toolWindowManager = m_toolWindowManager,
                .versionableSettings =
                    *(AideSettingsProvider::versionableSettings()),
                .unversionableSettings =
                    *(AideSettingsProvider::unversionableSettings()),
                .dialogParent         = m_mainWindow.get(),
                .settingsPageRegistry = m_settingsPageRegistry,
                .notificationManager  = *m_notificationManager,
                .createBanners =
                    [this] {
                        return std::make_unique<gui::TrackedBanners>(
                            *m_mainWindow);
                    },
                .appearanceManager  = m_appearanceManager,
                .closeCheckRegistry = m_closeCheckRegistry,
                .serviceRegistry    = m_serviceRegistry,
                .createLogger =
                    [](const std::string& name) {
                        return setupLogger(name);
                    }},
            m_logger);
        m_pluginProblemsNotifier =
            std::make_unique<core::PluginProblemsNotifier>(
                *m_notificationManager,
                *(AideSettingsProvider::unversionableSettings()));
        if (m_config.isEnabled(
                ApplicationConfig::Feature::PluginsSettingsPage)) {
            auto page = std::make_shared<gui::PluginsSettingsPage>(
                *m_pluginManager, *m_pluginManager,
                [this](const QString& group) {
                    return m_config.pluginGroupDisplayName(group);
                },
                m_urlLauncher, &m_appearanceManager);
            page->setRestartFunction(m_config.restartFunction());
            m_settingsPageRegistry.addPage(page);
        }
    }
}

std::vector<aide::PluginRecord> ApplicationBuilder::startPlugins()
{
    m_serviceRegistry.closeClientPublishing();
    if (m_pluginManager == nullptr) { return {}; }
    const bool isFirstCall = !m_pluginManager->wasStartRequested();
    auto notRunning        = m_pluginManager->startPlugins();
    if (isFirstCall) {
        m_pluginProblemsNotifier->notify(
            m_pluginManager->plugins(),
            m_pluginManager->unexpectedlyNotRunning());
    }
    return notRunning;
}

const aide::PluginListInterface& ApplicationBuilder::plugins() const
{
    if (m_pluginManager == nullptr) { return m_noPlugins; }
    return *m_pluginManager;
}

void ApplicationBuilder::warnIfPluginsNotStarted() const
{
    if (m_pluginManager == nullptr || m_pluginManager->wasStartRequested()) {
        return;
    }
    m_logger->warn(
        "The event loop runs, but no plugin does: the application hasn't "
        "called Application::startPlugins()");
}

void ApplicationBuilder::stopPlugins()
{
    if (m_pluginManager != nullptr) { m_pluginManager->stopPlugins(); }
}

aide::AppearanceManager& ApplicationBuilder::appearanceManager()
{
    return m_appearanceManager;
}

const aide::core::ShowHelpUseCase& ApplicationBuilder::showHelpUseCase() const
{
    return m_showHelpUseCase;
}

aide::ToolWindowManagerInterface& ApplicationBuilder::toolWindowManager()
{
    return m_toolWindowManager;
}

aide::CloseCheckRegistryInterface& ApplicationBuilder::closeCheckRegistry()
{
    return m_closeCheckRegistry;
}

aide::ServicePublisherInterface& ApplicationBuilder::services()
{
    return m_serviceRegistry;
}

bool ApplicationBuilder::enableNotificationsToolWindow(
    const BuiltInToolWindowOptions& options)
{
    return gui::enableNotificationsToolWindow(
        m_toolWindowManager, *m_mainWindow, *m_notificationManager,
        *(AideSettingsProvider::versionableSettings()), options);
}

bool ApplicationBuilder::enableLogToolWindow(
    const BuiltInToolWindowOptions& options)
{
    return gui::enableLogToolWindow(m_toolWindowManager, options);
}

const aide::ApplicationConfig& ApplicationBuilder::config() const
{
    return m_config;
}

LoggerPtr ApplicationBuilder::logger() const
{
    return m_logger;
}

LoggerPtr ApplicationBuilder::setupLogger(const std::string& loggerName)
{
    return core::LoggerFactory::createLogger(loggerName);
}

// Used by the initializer of m_logger.
// cppcheck-suppress unusedPrivateFunction
LoggerPtr ApplicationBuilder::setupLogger()
{
    return core::LoggerFactory::createLogger();
}

std::shared_ptr<MainWindow> ApplicationBuilder::mainWindow() const
{
    return m_mainWindow;
}

std::shared_ptr<aide::AideSettingsProvider>
ApplicationBuilder::settingsProvider() const
{
    return m_settingsProvider;
}

aide::ActionRegistryInterfacePtr ApplicationBuilder::actionRegistry() const
{
    return m_actionRegistry;
}

aide::NotificationManagerInterface& ApplicationBuilder::notificationManager()
    const
{
    return *m_notificationManager;
}

aide::core::SettingsPageRegistry& ApplicationBuilder::settingsPageRegistry()
{
    return m_settingsPageRegistry;
}
