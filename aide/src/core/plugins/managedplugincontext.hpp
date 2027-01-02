#ifndef AIDE_MANAGED_PLUGIN_CONTEXT_HPP
#define AIDE_MANAGED_PLUGIN_CONTEXT_HPP

#include <cstdint>
#include <functional>
#include <string>

#include <QPointer>

#include <aide/hierarchicalid.hpp>
#include <aide/loggerinterface.hpp>
#include <aide/plugincontext.hpp>
#include <aide/plugindescriptor.hpp>
#include <aide/pluginid.hpp>

#include "contributiongate.hpp"
#include "pluginappearance.hpp"
#include "pluginbanners.hpp"
#include "plugincentralwidget.hpp"
#include "pluginclosechecks.hpp"
#include "plugincontributions.hpp"
#include "pluginhelptopics.hpp"
#include "pluginnotifications.hpp"
#include "pluginservices.hpp"
#include "pluginsettings.hpp"
#include "pluginsettingspages.hpp"

class QWidget;

namespace aide
{
    class ActionRegistryInterface;
    class AppearanceManager;
    class NotificationManagerInterface;
    class SettingsInterface;
    class ToolWindowManagerInterface;
} // namespace aide

namespace aide::core
{
    class CloseCheckRegistry;
    class ServiceRegistry;
    class SettingsPageRegistry;
    class ShowHelpUseCase;

    /// What Plugins get access to, limited by their Plugin Contexts. The
    /// referenced objects must outlive the contexts.
    struct PluginContextResources
    {
        ActionRegistryInterface& actionRegistry;
        ToolWindowManagerInterface& toolWindowManager;
        SettingsInterface& versionableSettings;
        SettingsInterface& unversionableSettings;
        QPointer<QWidget> dialogParent;
        SettingsPageRegistry& settingsPageRegistry;
        NotificationManagerInterface& notificationManager;
        /// Shows the Banners of one Plugin; empty if there are none.
        RemovableBannersFactory createBanners;
        /// Where the Plugin the client named sets the central widget; null
        /// if there is no main window.
        QPointer<MainWindowInterface> mainWindow;
        AppearanceManager& appearanceManager;
        CloseCheckRegistry& closeCheckRegistry;
        ServiceRegistry& serviceRegistry;
        /// Opens the Plugins' Help Topics on their help sites.
        ShowHelpUseCase& help;
        /// Returns the logger with the given name, the same one for the same
        /// name. Called on any thread.
        std::function<LoggerPtr(const std::string&)> createLogger;
        /// Installs the translations compiled into the Plugin with the given
        /// ID, for the application's language; called after the library is
        /// loaded, before start(). May be empty.
        std::function<void(const PluginId&)> installTranslations;
        /// Removes what installTranslations installed, after the Plugin
        /// object is destroyed. May be empty.
        std::function<void(const PluginId&)> removeTranslations;
    };

    /// The Plugin Context of one start of a Plugin.
    class ManagedPluginContext : public PluginContext
    {
    public:
        /// @param closeCheckPrecedence of the Plugin's Close Checks, see
        /// CloseCheckRegistry::registerCloseCheck().
        /// @param dependencies the Plugin IDs of the running dependencies,
        /// whose Services the Plugin may find.
        /// @param logger for what aIDE has to say about the Plugin.
        /// @param setsCentralWidget whether the client named the Plugin with
        /// ApplicationConfig::setCentralWidgetPlugin().
        ManagedPluginContext(PluginDescriptor descriptor,
                             PluginContextResources resources,
                             std::uint64_t closeCheckPrecedence,
                             DependencyIds dependencies, LoggerPtr logger,
                             bool setsCentralWidget = false);

        /// Removes everything the Plugin added and accepts nothing more. Call
        /// it before destroying the Plugin object.
        void removeContributions();

        /// Refuses the Plugin's Services from now on. Call it when its
        /// start() returned.
        void endStart();

        [[nodiscard]] const PluginDescriptor& descriptor() const override;

        [[nodiscard]] HierarchicalId makeId(const char* level) const override;

        [[nodiscard]] LoggerPtr logger() const override;

        [[nodiscard]] LoggerPtr logger(const std::string& name) const override;

        [[nodiscard]] SettingsInterface& versionableSettings() override;

        [[nodiscard]] SettingsInterface& unversionableSettings() override;

        [[nodiscard]] QWidget* dialogParent() const override;

        [[nodiscard]] ActionContributionsInterface& actions() override;

        [[nodiscard]] MenuContributionsInterface& menus() override;

        [[nodiscard]] ToolWindowContributionsInterface& toolWindows() override;

        [[nodiscard]] SettingsPageContributionsInterface& settingsPages()
            override;

        [[nodiscard]] NotificationContributionsInterface& notifications()
            override;

        [[nodiscard]] BannerContributionsInterface& banners() override;

        [[nodiscard]] AppearanceContributionsInterface& appearance() override;

        [[nodiscard]] CloseCheckRegistryInterface& closeChecks() override;

        [[nodiscard]] ServicesInterface& services() override;

        bool declareHelpTopic(const HelpTopicId& id) override;

        bool setCentralWidget(QWidget* widget) override;

    private:
        PluginDescriptor m_descriptor;
        // The Plugin ID as a level of HierarchicalIds, which don't copy it.
        const char* m_idLevel;
        PluginContextResources m_resources;
        LoggerPtr m_pluginLogger;
        PluginSettings m_versionableSettings;
        PluginSettings m_unversionableSettings;
        ContributionGate m_gate;
        PluginContributions m_contributions;
        PluginSettingsPages m_settingsPages;
        PluginNotifications m_notifications;
        PluginBanners m_banners;
        PluginCentralWidget m_centralWidget;
        PluginAppearance m_appearance;
        PluginCloseChecks m_closeChecks;
        PluginHelpTopics m_helpTopics;
        PluginServices m_services;
    };
} // namespace aide::core

#endif // AIDE_MANAGED_PLUGIN_CONTEXT_HPP
