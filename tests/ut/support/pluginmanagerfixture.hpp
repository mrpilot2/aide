#ifndef AIDE_PLUGIN_MANAGER_FIXTURE_HPP
#define AIDE_PLUGIN_MANAGER_FIXTURE_HPP

#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <QString>
#include <QStringList>
#include <QWidget>

#include <aide/appearancemanager.hpp>
#include <aide/notificationmanager.hpp>
#include <aide/plugindescriptor.hpp>
#include <aide/pluginid.hpp>
#include <aide/pluginrecord.hpp>
#include <aide/pluginrules.hpp>
#include <aide/pluginsdkinfo.hpp>
#include <aide/settings/settingspageregistry.hpp>

#include "fakebannerhost.hpp"
#include "fakemainwindow.hpp"
#include "inmemorypluginloader.hpp"
#include "mainwindow/closecheckregistry.hpp"
#include "mocksettings.hpp"
#include "plugins/enabledchoices.hpp"
#include "plugins/managedplugincontext.hpp"
#include "plugins/pluginmanager.hpp"
#include "plugins/serviceregistry.hpp"
#include "recordinglogger.hpp"
#include "toolwindowsession.hpp"
#include "trackedbanners.hpp"

namespace aide::test
{
    /// Creates PluginManagers for the plugins a test adds to the loader. What
    /// the plugins contribute goes to the registries of @p session.
    struct PluginManagerFixture
    {
        [[nodiscard]] std::unique_ptr<core::PluginManager> createManager(
            const QStringList& locations = {"/plugins"},
            const PluginSdkInfo& sdk     = {
                    .applicationId    = "com.example.myapplication",
                    .pluginApiVersion = "4"})
        {
            return std::make_unique<core::PluginManager>(
                loader, locations,
                core::RunningApplication{
                    .displayName = "MyApplication",
                    .sdk         = sdk,
                    .buildValues = InMemoryPluginLoader::aideBuildValues()},
                rules, core::EnabledChoices{settings},
                core::PluginContextResources{
                    .actionRegistry        = *session.registry,
                    .toolWindowManager     = session.manager,
                    .versionableSettings   = settings,
                    .unversionableSettings = unversionableSettings,
                    .dialogParent          = &mainWindow,
                    .settingsPageRegistry  = settingsPages,
                    .notificationManager   = notifications,
                    .createBanners =
                        [this] {
                            return std::make_unique<gui::TrackedBanners>(
                                bannerHost);
                        },
                    .mainWindow         = &centralWidgetHost,
                    .appearanceManager  = appearance,
                    .closeCheckRegistry = closeChecks,
                    .serviceRegistry    = services,
                    .help               = session.help,
                    .createLogger       = [this](const std::string& name)
                        -> LoggerPtr { return pluginLogger(name); },
                    .installTranslations =
                        [this](const PluginId& id) {
                            translationEvents.push_back(
                                "install " + id.value().toStdString());
                        },
                    .removeTranslations =
                        [this](const PluginId& id) {
                            if (failRemovingTranslations) {
                                throw std::runtime_error("no translator");
                            }
                            translationEvents.push_back(
                                "remove " + id.value().toStdString());
                        }},
                logger, crashRecovery);
        }

        // The logger plugins get under the given name.
        std::shared_ptr<RecordingLogger> pluginLogger(const std::string& name)
        {
            auto& result = pluginLoggers[name];
            if (result == nullptr) {
                result = std::make_shared<RecordingLogger>();
            }
            return result;
        }

        // The first plugin with the given ID; fails the test if there is none.
        static PluginRecord record(const core::PluginManager& manager,
                                   const QString& id)
        {
            const auto plugin = manager.plugin(PluginId{id});
            if (plugin) { return *plugin; }
            FAIL("no plugin " << id.toStdString());
            throw std::logic_error("unreachable");
        }

        static PluginFilter refuse(const QString& id)
        {
            return [id](const PluginDescriptor& descriptor)
                       -> std::optional<QString> {
                if (descriptor.id() == PluginId{id}) { return "Not licensed"; }
                return std::nullopt;
            };
        }

        InMemoryPluginLoader loader;
        PluginRules rules;
        // No crash markers by default.
        core::CrashRecovery crashRecovery;
        MockSettings settings;
        MockSettings unversionableSettings;
        ToolWindowSession session;
        core::SettingsPageRegistry settingsPages;
        NotificationManager notifications{settings};
        FakeBannerHost bannerHost;
        // Where the plugin named in rules.centralWidgetPlugin sets the central
        // widget.
        FakeMainWindow centralWidgetHost;
        std::shared_ptr<MockSettings> appearanceSettings{
            std::make_shared<MockSettings>()};
        AppearanceManager appearance{appearanceSettings};
        QWidget mainWindow;
        std::map<std::string, std::shared_ptr<RecordingLogger>> pluginLoggers;
        // "install <id>" and "remove <id>" of the plugins' translations; tests
        // may add the plugins' calls.
        std::vector<std::string> translationEvents;
        // Makes removing translations throw "no translator".
        bool failRemovingTranslations{false};
        std::shared_ptr<RecordingLogger> logger{
            std::make_shared<RecordingLogger>()};
        core::CloseCheckRegistry closeChecks{logger};
        core::ServiceRegistry services{logger};
    };
} // namespace aide::test

#endif // AIDE_PLUGIN_MANAGER_FIXTURE_HPP
