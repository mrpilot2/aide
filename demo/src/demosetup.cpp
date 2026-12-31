#include "demosetup.hpp"

#include <memory>
#include <tuple>
#include <utility>

#include <QColor>
#include <QDir>
#include <QIcon>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QSplitter>
#include <QString>
#include <QTreeView>
#include <QUrl>

#include <aide/aideconstants.hpp>
#include <aide/aidesettingsprovider.hpp>
#include <aide/application.hpp>
#include <aide/builtintoolwindows.hpp>
#include <aide/colorscheme.hpp>
#include <aide/gui/widgets/notificationview.hpp>
#include <aide/helptopicid.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/mainwindowinterface.hpp>
#include <aide/menucontainerinterface.hpp>
#include <aide/notificationdisplaytype.hpp>
#include <aide/notificationgroup.hpp>
#include <aide/notificationmanagerinterface.hpp>
#include <aide/pluginrecord.hpp>
#include <aide/servicepublisherinterface.hpp>
#include <aide/settings/settingspageregistry.hpp>
#include <aide/settingsinterface.hpp>
#include <aide/theme.hpp>
#include <aide/themetokens.hpp>
#include <aide/toolwindowdescriptor.hpp>
#include <aide/toolwindowmanagerinterface.hpp>
#include <aide/widgethelptopic.hpp>
#include <demo/demomenu.hpp>
#include <demo/workspaceservice.hpp>

#include "colorschemereactor.hpp"
#include "demosettingspage.hpp"
#include "demoworkspace.hpp"
#include "desktopurllauncher.hpp"
#include "notificationlauncherdialog.hpp"
#include "reportbugpreviewlauncher.hpp"

#ifdef AIDE_DEMO_PLUGINS
#include <AideDemoPluginSdk/pluginsdkinfo.hpp>
#endif

using aide::constants::CONSTANTS;

namespace
{
    // Help Topic of the demo's central widget (Context Help in the
    // workspace). Settings pages declare their topics themselves, see
    // DemoSettingsPage::helpTopicId().
    const aide::HelpTopicId& workspaceHelpTopic()
    {
        static const aide::HelpTopicId topic{QStringLiteral("demo-workspace")};
        return topic;
    }

    // Help Topic of the demo's Project Tool Window.
    const aide::HelpTopicId& projectHelpTopic()
    {
        static const aide::HelpTopicId topic{QStringLiteral("demo-project")};
        return topic;
    }

    bool toolWindowsEnabled(const aide::Application& app)
    {
        return app.config().isEnabled(
            aide::ApplicationConfig::Feature::ToolWindows);
    }

    QWidget* createProjectTree(demo::DemoWorkspace& workspace)
    {
        auto* tree = new QTreeView;
        tree->setModel(&workspace.projectModel());
        tree->setHeaderHidden(true);
        tree->setEditTriggers(QAbstractItemView::NoEditTriggers);
        tree->expandAll();
        return tree;
    }

    // The demo's own Client Token: the accent of the workspace description,
    // with one value per Color Scheme. Demo Blue overrides it.
    const QString& demoAccentToken()
    {
        static const QString token{QStringLiteral("demo-accent")};
        return token;
    }

    constexpr QRgb LIGHT_DEMO_ACCENT{0x8A4FBF};
    constexpr QRgb DARK_DEMO_ACCENT{0xC39BEA};
    constexpr QRgb DEMO_BLUE_DEMO_ACCENT{0x1A4F9C};

    // Client QSS, applied in every Theme after aIDE's style sheet. It mixes
    // the demo's Client Token with aIDE Design Tokens.
    QString demoStyleSheet()
    {
        return QStringLiteral(
            "QLabel#demoDescription {"
            " border-left: ${space-xs} solid ${demo-accent};"
            " padding: ${space-md}; color: ${text-muted}; }");
    }

    // A client-defined Theme: a Light Color Scheme overriding only the
    // colour tokens that make it blue. Every other token falls back to
    // aIDE's Light set.
    aide::Theme demoBlueTheme()
    {
        constexpr QRgb blueWindow{0xDCEBFF};
        constexpr QRgb blueSurface{0xC8DCFF};
        const aide::ThemeColors blueColors{.window  = QColor(blueWindow),
                                           .altBase = QColor(blueWindow),
                                           .surface = QColor(blueSurface)};
        // Demo Blue ships its own icon set (white glyphs on a blue badge) so
        // it is easily told apart from aIDE's built-in aide-dark / aide-light
        // icons. The theme name must match the directory under the search
        // path (see demo_icons.qrc: :/demo/icons/demo-blue/index.theme).
        return {.name            = "Demo Blue",
                .colorScheme     = aide::ColorScheme::Light,
                .colors          = blueColors,
                .clientColors    = {{demoAccentToken(),
                                     QColor(DEMO_BLUE_DEMO_ACCENT)}},
                .iconThemeName   = "demo-blue",
                .iconSearchPaths = {":/demo/icons"}};
    }
} // namespace

namespace demo
{
    aide::ApplicationConfig demoConfig(aide::UrlLauncherPtr browser)
    {
        if (browser == nullptr) {
            browser = std::make_shared<DesktopUrlLauncher>();
        }

        // The demo keeps every built-in feature enabled and passes the
        // config explicitly to show the API. A consumer that did not want
        // the View -> Full Screen action would disable it here, e.g.:
        //   config.setEnabled(
        //       aide::ApplicationConfig::Feature::ViewFullscreenAction,
        //       false);
        //
        // Two exceptions: ShowLogInFileManagerAction and ReportBugAction
        // default to disabled since they are only appropriate for
        // developer-facing consumer applications. The demo opts in
        // explicitly so both features are visibly exercised by anyone
        // running it.
        //
        // ReportBugAction also gets a demo-supplied UrlLauncherInterface
        // override, so clicking the action shows a preview dialog of the
        // ticket that would have been filed instead of opening a real
        // browser and filing a real issue against aIDE's own repository.
        // All other URLs (Help Pages) still go to @p browser.
        //
        // Help points at the demo's End-User Help site (demo/help), published
        // to GitHub Pages. Every widget topic set with aide::setHelpTopic() is
        // declared here, so the demo help test can check each one has a page.
        //
        // Demo Blue, the demo-accent Client Token and the demo's client QSS
        // are registered here rather than on the AppearanceManager after
        // construction, so a persisted choice of Demo Blue is applied once
        // at startup, complete, without first showing the System Theme.
        aide::ApplicationConfig config;
        config
            .setEnabled(
                aide::ApplicationConfig::Feature::ShowLogInFileManagerAction,
                true)
            .setEnabled(aide::ApplicationConfig::Feature::ReportBugAction, true)
            .setUrlLauncher(
                // cppcheck-suppress accessMoved
                std::make_shared<ReportBugPreviewLauncher>(std::move(browser)))
            .setHelpBaseUrl(QUrl(
                QStringLiteral("https://mrpilot2.github.io/aide/demo-help/")))
            .declareHelpTopic(workspaceHelpTopic())
            .defineToken(demoAccentToken(), QColor(LIGHT_DEMO_ACCENT),
                         QColor(DARK_DEMO_ACCENT))
            .addStyleSheet(demoStyleSheet())
            .registerTheme(demoBlueTheme());

        // Tool Windows need aIDE's optional Tool Windows build component;
        // without it the demo runs with a plain main window.
        if (aide::ApplicationConfig::isAvailable(
                aide::ApplicationConfig::Feature::ToolWindows)) {
            config.setEnabled(aide::ApplicationConfig::Feature::ToolWindows,
                              true);
        }

        // Plugins need a shared aIDE. The demo's are built into the folder
        // "plugins" next to its executable, against the demo's Plugin SDK
        // (demo/sdk). "Samples" is the "group" in their plugin.json.
#ifdef AIDE_DEMO_PLUGINS
        if (aide::ApplicationConfig::isAvailable(
                aide::ApplicationConfig::Feature::Plugins)) {
            config.setEnabled(aide::ApplicationConfig::Feature::Plugins, true)
                .addPluginLocation(QStringLiteral("plugins"))
                .setPluginSdk(aidedemo::pluginSdkInfo())
                .setPluginGroupDisplayName(QStringLiteral("Samples"),
                                           QApplication::tr("Samples"));
        }
#endif
        return config;
    }

    DemoParts::DemoParts()  = default;
    DemoParts::~DemoParts() = default;

    std::unique_ptr<DemoParts> setUpDemo(const aide::Application& app)
    {
        auto parts = std::make_unique<DemoParts>();

        addSystemIconSearchPath(app);
        parts->colorSchemeReactor = watchColorScheme(app);

        parts->workspace =
            std::make_unique<DemoWorkspace>(app.notificationManager());
        app.services().publish<WorkspaceService>(*parts->workspace);

        buildCentralWidget(app);
        registerToolWindows(app, *parts->workspace);
        registerDemoSettingsPages(app);

        extendFileMenu(app);
        addNotificationLogToggle(app);
        buildDemoMenu(app);

        return parts;
    }

    void startPlugins(aide::Application& app)
    {
        // The demo requires no Plugin, so none can be missing.
        std::ignore = app.startPlugins();
    }

    void addSystemIconSearchPath(const aide::Application& app)
    {
        app.appearanceManager().addIconSearchPath(
            "System", iconPathForScheme(app.appearanceManager().colorScheme()));
    }

    std::unique_ptr<ColorSchemeReactor> watchColorScheme(
        const aide::Application& app)
    {
        // Update demo icon search path when the OS color scheme changes.
        auto reactor =
            std::make_unique<ColorSchemeReactor>(app.appearanceManager());
        QObject::connect(&app.appearanceManager(),
                         &aide::AppearanceManager::colorSchemeChanged,
                         reactor.get(),
                         &ColorSchemeReactor::onColorSchemeChanged);
        return reactor;
    }

    void buildCentralWidget(const aide::Application& app)
    {
        auto mainWindow = app.mainWindow();

        auto* description(new QLabel(
            QApplication::translate(
                "",
                "This text uses the translation system of aIDE library "
                "within the demo application"),
            mainWindow.get()));
        // Styled by the demo's client QSS (see demoStyleSheet()).
        description->setObjectName("demoDescription");

        // With Tool Windows the notification log is the built-in
        // Notifications Tool Window (see registerToolWindows()).
        if (toolWindowsEnabled(app)) {
            mainWindow->setCentralWidget(description);
            aide::setHelpTopic(description, workspaceHelpTopic());
            return;
        }

        // Without them the demo places the Notification view itself, on the
        // right: aIDE-owned (#155) and already wired so its "Notification
        // Settings..." entries open Settings on the Notifications page.
        auto demoSettings = aide::AideSettingsProvider::unversionableSettings();
        auto* notificationView = mainWindow->notificationLogView();

        auto* centralSplitter = new QSplitter(Qt::Horizontal, mainWindow.get());
        centralSplitter->addWidget(description);
        centralSplitter->addWidget(notificationView);
        mainWindow->setCentralWidget(centralSplitter);
        aide::setHelpTopic(centralSplitter, workspaceHelpTopic());

        if (const auto splitterState =
                demoSettings
                    ->value(aide::HierarchicalId("Demo")("NotificationLog")(
                        "SplitterState"))
                    .toByteArray();
            !splitterState.isEmpty()) {
            centralSplitter->restoreState(splitterState);
        }
    }

    void registerToolWindows(const aide::Application& app,
                             DemoWorkspace& workspace)
    {
        if (!toolWindowsEnabled(app)) { return; }

        // The factory runs the first time the Project Tool Window is shown.
        constexpr int projectWidth{260};
        app.toolWindowManager().registerToolWindow(
            aide::ToolWindowDescriptor{aide::HierarchicalId("Project"),
                                       QApplication::tr("Project")}
                .setIcon(QIcon::fromTheme("folder"))
                .setDefaultPlace(aide::ToolWindowAnchor::Left,
                                 aide::ToolWindowSplit::Primary)
                .setInitiallyVisible(true)
                .setInitialSize(projectWidth)
                .setDefaultShortcut(QKeySequence(Qt::ALT | Qt::Key_1))
                .setHelpTopic(projectHelpTopic()),
            [&workspace] { return createProjectTree(workspace); });

        // aIDE's built-in Notifications Tool Window comes without a
        // shortcut; the demo picks one.
        app.enableNotificationsToolWindow(
            aide::BuiltInToolWindowOptions{}
                .setDefaultPlace(aide::ToolWindowAnchor::Right,
                                 aide::ToolWindowSplit::Primary)
                .setInitiallyVisible(false)
                .setDefaultShortcut(QKeySequence(Qt::ALT | Qt::Key_2)));

        // The built-in Log Tool Window shows the demo's log live; like the
        // Notifications one it has no shortcut of its own.
        app.enableLogToolWindow(
            aide::BuiltInToolWindowOptions{}
                .setDefaultPlace(aide::ToolWindowAnchor::Bottom,
                                 aide::ToolWindowSplit::Primary)
                .setInitiallyVisible(true)
                .setDefaultShortcut(QKeySequence(Qt::ALT | Qt::Key_3)));
    }

    void registerDemoSettingsPages(const aide::Application& app)
    {
        app.settingsPageRegistry().addPage(std::make_unique<DemoSettingsPage>(
            aide::HierarchicalId("Demo Page 1")("Demo Subpage 1")(
                "Demo Subpage 1.1"),
            aide::AideSettingsProvider::unversionableSettings()));
        app.settingsPageRegistry().addPage(std::make_unique<DemoSettingsPage>(
            aide::HierarchicalId("Demo Page 1")("Demo Subpage 1")(
                "Demo Subpage 1.2"),
            aide::AideSettingsProvider::unversionableSettings()));
    }

    QAction* extendFileMenu(const aide::Application& app)
    {
        auto mainWindow     = app.mainWindow();
        auto actionRegistry = app.actionRegistry();

        auto* actionNewProject =
            new QAction(QApplication::tr("New project ..."), mainWindow.get());
        QObject::connect(actionNewProject, &QAction::triggered, [mainWindow]() {
            QMessageBox::information(
                mainWindow.get(), QApplication::tr("Menu Extension"),
                QApplication::tr("This action shows the menu extension "
                                 "capabilities of aIDE."));
        });

        const auto newProjectId = CONSTANTS().MENU_FILE.addLevel("New");
        actionRegistry->registerAction(actionNewProject, newProjectId);
        actionRegistry->addActionToMenu(CONSTANTS().MENU_FILE, newProjectId,
                                        CONSTANTS().FILE_SETTINGS);
        actionRegistry->addSeparatorToMenu(CONSTANTS().MENU_FILE,
                                           CONSTANTS().FILE_SETTINGS);

        return actionNewProject;
    }

    QAction* addNotificationLogToggle(const aide::Application& app)
    {
        // With Tool Windows the Notifications Tool Window has its own
        // toggle: its activate action under Window > Tool Windows.
        if (toolWindowsEnabled(app)) { return nullptr; }

        auto mainWindow     = app.mainWindow();
        auto actionRegistry = app.actionRegistry();

        // Checkable "Notification Log" toggle in the View menu (created by
        // aIDE itself since ViewFullscreenAction defaults on and the demo
        // does not disable it). Visibility and splitter width persist across
        // restarts via the demo's unversionable settings.
        auto* notificationView = mainWindow->notificationLogView();
        auto* centralSplitter =
            qobject_cast<QSplitter*>(mainWindow->centralWidget());
        auto demoSettings = aide::AideSettingsProvider::unversionableSettings();

        const auto notificationLogVisibleKey{
            aide::HierarchicalId("Demo")("NotificationLog")("Visible")};
        const auto notificationLogSplitterKey{
            aide::HierarchicalId("Demo")("NotificationLog")("SplitterState")};

        const bool notificationLogVisible =
            demoSettings->value(notificationLogVisibleKey, true).toBool();
        notificationView->setVisible(notificationLogVisible);

        auto* actionNotificationLog =
            new QAction(QApplication::tr("Notification Log"), mainWindow.get());
        actionNotificationLog->setCheckable(true);
        actionNotificationLog->setChecked(notificationLogVisible);

        const auto notificationLogId =
            CONSTANTS().MENU_VIEW.addLevel("Notification Log");
        actionRegistry->registerAction(actionNotificationLog,
                                       notificationLogId);
        actionRegistry->addActionToMenu(CONSTANTS().MENU_VIEW,
                                        notificationLogId);

        QObject::connect(
            actionNotificationLog, &QAction::toggled, notificationView,
            [notificationView, demoSettings,
             notificationLogVisibleKey =
                 notificationLogVisibleKey](bool checked) {
                notificationView->setVisible(checked);
                demoSettings->setValue(notificationLogVisibleKey, checked);
                demoSettings->save();
            });

        if (centralSplitter != nullptr) {
            QObject::connect(
                centralSplitter, &QSplitter::splitterMoved, centralSplitter,
                [centralSplitter, demoSettings,
                 notificationLogSplitterKey = notificationLogSplitterKey]() {
                    demoSettings->setValue(notificationLogSplitterKey,
                                           centralSplitter->saveState());
                    demoSettings->save();
                });
        }

        return actionNotificationLog;
    }

    QAction* buildDemoMenu(const aide::Application& app)
    {
        auto mainWindow           = app.mainWindow();
        auto actionRegistry       = app.actionRegistry();
        auto& notificationManager = app.notificationManager();

        // "Demo" menu (placed before "Help") with the Notifications launcher
        // (#164). Two demo NotificationGroups are registered once at startup
        // and shared with every launcher dialog instance the action opens.
        const auto demoBalloonGroupId{aide::HierarchicalId("Demo")("Balloon")};
        const auto demoStickyBalloonGroupId{
            aide::HierarchicalId("Demo")("Sticky Balloon")};

        notificationManager.registerGroup(
            {.id                 = demoBalloonGroupId,
             .displayName        = QApplication::tr("Demo Balloon"),
             .defaultDisplayType = aide::NotificationDisplayType::Balloon});
        notificationManager.registerGroup(
            {.id          = demoStickyBalloonGroupId,
             .displayName = QApplication::tr("Demo Sticky Balloon"),
             .defaultDisplayType =
                 aide::NotificationDisplayType::StickyBalloon});

        const auto demoMenuId = demo::demoMenuId();
        auto* menuDemoContainer{
            actionRegistry->createMenu(demoMenuId, mainWindow->menuBar())};
        auto* menuDemo{menuDemoContainer->menu()};
        menuDemo->setTitle(QApplication::tr("&Demo"));

        auto* actionNotifications =
            new QAction(QApplication::tr("Notifications"), mainWindow.get());
        const auto notificationsId = demoMenuId.addLevel("Notifications");
        actionRegistry->registerAction(actionNotifications, notificationsId);
        actionRegistry->addActionToMenu(demoMenuId, notificationsId);

        QObject::connect(
            actionNotifications, &QAction::triggered,
            [&notificationManager, mainWindow,
             demoBalloonGroupId       = demoBalloonGroupId,
             demoStickyBalloonGroupId = demoStickyBalloonGroupId]() {
                demo::NotificationLauncherDialog dialog(
                    notificationManager, *mainWindow, demoBalloonGroupId,
                    demoStickyBalloonGroupId, mainWindow.get());
                dialog.exec();
            });

        // clang-format off
        mainWindow->menuBar()->insertMenu(
            actionRegistry->getMenuContainer(CONSTANTS().MENU_HELP).value()->menu()->menuAction(), /* NOLINT(bugprone-unchecked-optional-access) */
            menuDemo);
        // clang-format on

        return actionNotifications;
    }
} // namespace demo
