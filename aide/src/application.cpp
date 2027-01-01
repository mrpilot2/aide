
#include <QThread>
#include <QTimer>

#include <aide/aidesettingsprovider.hpp>
#include <aide/application.hpp>
#include <aide/applicationconfig.hpp>
#include <aide/logger/loggerfactory.hpp>
#include <aide/mainwindowinterface.hpp>
#include <aide/pluginlistinterface.hpp>
#include <aide/pluginrecord.hpp>
#include <aide/servicepublisherinterface.hpp>

#include "applicationbuilder.hpp"
#include "gui/mainwindow.hpp"
#include "settings/qtsettings.hpp"

using aide::Application;
using aide::ApplicationBuilder;
using aide::HelpTopicId;
using aide::LoggerPtr;
using aide::PluginId;
using aide::gui::TranslatorInterface;

// NOLINTNEXTLINE
Application::Application(int& argc, char* argv[])
    : Application(argc, argv, ApplicationConfig{})
{}

// NOLINTNEXTLINE
Application::Application(int& argc, char* argv[],
                         const ApplicationConfig& config)
    : QApplication(argc, argv)
{
    AideSettingsProvider::provideVersionableSettings(
        std::make_shared<QtSettings>(true));
    AideSettingsProvider::provideUnVersionableSettings(
        std::make_shared<QtSettings>(false));
    m_appBuilder = std::make_shared<ApplicationBuilder>(config);

    if (!isOrganizationNameSet()) {
        throw std::runtime_error(
            "Application name and organization name need to be set before "
            "creating an aide::Application. This ensures that the logger uses "
            "a meaningful file path and that settings are stored in a "
            "meaningful location.");
    }

    connect(this, &QCoreApplication::aboutToQuit, this,
            [this] { m_appBuilder->stopPlugins(); });

    if (config.isEnabled(ApplicationConfig::Feature::Plugins)) {
        auto* loopWatcher = new QTimer(this);
        connect(loopWatcher, &QTimer::timeout, this, [this, loopWatcher] {
            // Not yet the event loop, but a processEvents() before it.
            if (QThread::currentThread()->loopLevel() == 0) { return; }
            loopWatcher->stop();
            loopWatcher->deleteLater();
            m_appBuilder->warnIfPluginsNotStarted();
        });
        loopWatcher->start(0);
    }

    constexpr int delayedSetupTimeInMs(1000);
    // NOLINTNEXTLINE
    auto* timer = new QTimer(this);
    timer->setSingleShot(true);
    connect(timer, &QTimer::timeout, [=]() {
        QApplication::setApplicationDisplayName("");
        timer->deleteLater();
    });
    timer->start(delayedSetupTimeInMs);
}

LoggerPtr Application::logger()
{
    return logger(QApplication::applicationName().toStdString());
}

LoggerPtr Application::logger(const std::string& loggerName)
{
    return ApplicationBuilder::setupLogger(loggerName);
}

void Application::disableLoggingToConsole()
{
    core::LoggerFactory::disableLoggingToConsole();
}

std::shared_ptr<aide::core::MainWindowInterface> Application::mainWindow() const
{
    return m_appBuilder->mainWindow();
}

bool Application::isOrganizationNameSet()
{
    return !organizationName().isEmpty();
}

std::shared_ptr<TranslatorInterface> Application::translator() const
{
    return m_appBuilder->mainWindow()->translator();
}

std::shared_ptr<aide::AideSettingsProvider> Application::settingsProvider()
    const
{
    return m_appBuilder->settingsProvider();
}

aide::ActionRegistryInterfacePtr Application::actionRegistry() const
{
    return m_appBuilder->actionRegistry();
}

aide::NotificationManagerInterface& Application::notificationManager() const
{
    return m_appBuilder->notificationManager();
}

aide::core::SettingsPageRegistry& Application::settingsPageRegistry() const
{
    return m_appBuilder->settingsPageRegistry();
}

aide::AppearanceManager& Application::appearanceManager() const
{
    return m_appBuilder->appearanceManager();
}

const aide::ApplicationConfig& Application::config() const
{
    return m_appBuilder->config();
}

aide::ToolWindowManagerInterface& Application::toolWindowManager() const
{
    return m_appBuilder->toolWindowManager();
}

aide::CloseCheckRegistryInterface& Application::closeCheckRegistry() const
{
    return m_appBuilder->closeCheckRegistry();
}

std::vector<aide::PluginRecord> Application::startPlugins()
{
    return m_appBuilder->startPlugins();
}

aide::ServicePublisherInterface& Application::services() const
{
    return m_appBuilder->services();
}

const aide::PluginListInterface& Application::plugins() const
{
    return m_appBuilder->plugins();
}

bool Application::showHelp(const HelpTopicId& id)
{
    return m_appBuilder->showHelpUseCase().showHelp(id);
}

bool Application::isHelpAvailable(const HelpTopicId& id) const
{
    return m_appBuilder->showHelpUseCase().isHelpAvailable(id);
}

bool Application::showHelpContents()
{
    return m_appBuilder->showHelpUseCase().showHelpContents();
}

std::vector<HelpTopicId> Application::declaredHelpTopics() const
{
    return m_appBuilder->showHelpUseCase().declaredHelpTopics();
}

std::vector<HelpTopicId> Application::declaredHelpTopics(
    const PluginId& id) const
{
    return m_appBuilder->showHelpUseCase().declaredHelpTopics(id);
}

bool Application::enableNotificationsToolWindow(
    const BuiltInToolWindowOptions& options) const
{
    return m_appBuilder->enableNotificationsToolWindow(options);
}

bool Application::enableLogToolWindow(
    const BuiltInToolWindowOptions& options) const
{
    return m_appBuilder->enableLogToolWindow(options);
}
