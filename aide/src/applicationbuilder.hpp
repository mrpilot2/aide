#ifndef AIDE_APPLICATION_BUILDER_HPP
#define AIDE_APPLICATION_BUILDER_HPP

#include <aide/aidesettingsprovider.hpp>
#include <aide/appearancemanager.hpp>
#include <aide/applicationconfig.hpp>
#include <aide/builtintoolwindows.hpp>
#include <aide/loggerinterface.hpp>
#include <aide/notificationmanager.hpp>
#include <aide/pluginlistinterface.hpp>
#include <aide/pluginrecord.hpp>
#include <aide/settings/settingspageregistry.hpp>
#include <settings/keymap/keymappage.hpp>

#include "actions/actionregistry.hpp"
#include "core/help/showhelpusecase.hpp"
#include "core/mainwindow/closecheckregistry.hpp"
#include "core/plugins/crashmarkers.hpp"
#include "core/plugins/managedplugincontext.hpp"
#include "core/plugins/noplugins.hpp"
#include "core/plugins/pluginmanager.hpp"
#include "core/plugins/pluginproblemsnotifier.hpp"
#include "core/plugins/qtpluginloader.hpp"
#include "core/plugins/serviceregistry.hpp"
#include "core/toolwindows/toolwindowappearance.hpp"
#include "core/toolwindows/toolwindowcommands.hpp"
#include "core/toolwindows/toolwindowlayoutcommands.hpp"
#include "core/toolwindows/toolwindowmanager.hpp"
#include "gui/mainwindow.hpp"
#include "gui/mainwindowcontroller.hpp"
#include "gui/notificationballoonhost.hpp"
#include "gui/settings/keymap/keymappagewidget.hpp"
#include "gui/settings/settingsdialog.hpp"
#include "gui/toolwindowlayoutnamedialog.hpp"
#include "mainwindow/applicationclose.hpp"
#include "mainwindow/mainwindowgeometryandstate.hpp"
#include "settings/keymap/keymappagewidgetcontroller.hpp"
#include "settings/showsettingsdialog.hpp"

namespace aide
{
    class ApplicationBuilder
    {
    public:
        explicit ApplicationBuilder(ApplicationConfig config = {});

        [[nodiscard]] const ApplicationConfig& config() const;

        [[nodiscard]] std::shared_ptr<aide::LoggerInterface> logger() const;

        [[nodiscard]] std::shared_ptr<aide::gui::MainWindow> mainWindow() const;

        [[nodiscard]] std::shared_ptr<AideSettingsProvider> settingsProvider()
            const;

        [[nodiscard]] ActionRegistryInterfacePtr actionRegistry() const;

        [[nodiscard]] NotificationManagerInterface& notificationManager() const;

        [[nodiscard]] aide::core::SettingsPageRegistry& settingsPageRegistry();

        [[nodiscard]] aide::AppearanceManager& appearanceManager();

        [[nodiscard]] const aide::core::ShowHelpUseCase& showHelpUseCase()
            const;

        [[nodiscard]] aide::ToolWindowManagerInterface& toolWindowManager();

        [[nodiscard]] aide::CloseCheckRegistryInterface& closeCheckRegistry();

        [[nodiscard]] aide::ServicePublisherInterface& services();

        bool enableNotificationsToolWindow(
            const BuiltInToolWindowOptions& options);

        bool enableLogToolWindow(const BuiltInToolWindowOptions& options);

        // The next four do nothing with Feature::Plugins off.

        // Returns the Required Plugins that aren't running.
        [[nodiscard]] std::vector<PluginRecord> startPlugins();
        void stopPlugins();
        void warnIfPluginsNotStarted() const;

        [[nodiscard]] const PluginListInterface& plugins() const;

        static LoggerPtr setupLogger(const std::string& loggerName);

    private:
        // The client's, or else one that asks the user in a dialog.
        [[nodiscard]] CrashRecoveryHandler crashRecoveryHandler();

        // cppcheck-suppress unusedPrivateFunction
        static LoggerPtr setupLogger();

        aide::LoggerPtr m_logger{ApplicationBuilder::setupLogger()};

        aide::core::SettingsPageRegistry m_settingsPageRegistry;

        aide::ApplicationConfig m_config;

        // After m_config: the client's appearance registrations are in
        // effect at the manager's first apply.
        aide::AppearanceManager m_appearanceManager{
            AideSettingsProvider::versionableSettings(), m_logger,
            m_config.appearanceRegistrations()};

        aide::UrlLauncherPtr m_urlLauncher;

        aide::core::ShowHelpUseCase m_showHelpUseCase;

        std::shared_ptr<AideSettingsProvider> m_settingsProvider;

        std::shared_ptr<aide::ActionRegistry> m_actionRegistry;

        std::shared_ptr<aide::NotificationManager> m_notificationManager;

        std::shared_ptr<aide::gui::MainWindow> m_mainWindow;

        std::unique_ptr<aide::gui::NotificationBalloonHost>
            m_notificationBalloonHost;

        std::shared_ptr<aide::gui::SettingsDialog> m_settingsDialog;

        aide::core::CloseCheckRegistry m_closeCheckRegistry;

        // The client's Services must outlive the plugins, which stop before
        // this is destroyed.
        aide::core::ServiceRegistry m_serviceRegistry;

        aide::core::ApplicationClose m_applicationClose;

        // After m_mainWindow: saves a pending arrangement from the main
        // window's Tool Window view when it is destroyed.
        aide::core::ToolWindowManager m_toolWindowManager;

        // The Window menu's commands; only with Tool Windows on.
        std::unique_ptr<aide::core::ToolWindowCommands> m_toolWindowCommands;

        // The Window menu's Layouts submenu and its name dialog; only with
        // Tool Windows on.
        std::unique_ptr<aide::gui::ToolWindowLayoutNameDialog>
            m_layoutNameDialog;
        std::unique_ptr<aide::core::ToolWindowLayoutCommands>
            m_toolWindowLayoutCommands;

        aide::core::MainWindowGeometryAndState m_mainWindowGeometryAndState;

        // Only with Tool Windows on.
        std::unique_ptr<aide::core::ToolWindowAppearanceSettings>
            m_toolWindowAppearance;

        aide::core::ShowSettingsDialog m_showSettingsDialog;

        aide::gui::SettingsDialogControllerPtr m_settingsDialogController;

        aide::gui::MainWindowControllerPtr m_mainController;

        std::unique_ptr<aide::gui::KeymapPageWidget> m_keyMapPageWidget;

        std::shared_ptr<core::KeymapPage> m_keyMapPage;

        aide::gui::KeyMapPageControllerPtr m_keymapPageController;

        // Last, so that plugins still running when the application is
        // destroyed stop while everything else exists. The notifier and the
        // manager only with Feature::Plugins on.
        aide::core::NoPlugins m_noPlugins;
        aide::core::QtPluginLoader m_pluginLoader;
        // Before the manager, which marks its calls into plugin code until it
        // is destroyed.
        std::unique_ptr<aide::core::CrashMarkers> m_crashMarkers;
        std::unique_ptr<aide::core::PluginProblemsNotifier>
            m_pluginProblemsNotifier;
        std::unique_ptr<aide::core::PluginManager> m_pluginManager;
    };
} // namespace aide
#endif // AIDE_APPLICATION_BUILDER_HPP
