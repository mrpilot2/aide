#ifndef DEMO_DEMO_SETUP_HPP
#define DEMO_DEMO_SETUP_HPP

#include <memory>

#include <QAction>

#include <aide/applicationconfig.hpp>
#include <aide/urllauncherinterface.hpp>

namespace aide
{
    class Application;
} // namespace aide

namespace demo
{
    class ColorSchemeReactor;
    class DemoWorkspace;

    /// What setUpDemo() builds that the application uses until it ends.
    struct DemoParts
    {
        DemoParts();
        ~DemoParts();

        DemoParts(const DemoParts&)            = delete;
        DemoParts& operator=(const DemoParts&) = delete;
        DemoParts(DemoParts&&)                 = delete;
        DemoParts& operator=(DemoParts&&)      = delete;

        /// See watchColorScheme().
        std::unique_ptr<ColorSchemeReactor> colorSchemeReactor;
        /// The project and the demo::WorkspaceService of the Plugins.
        std::unique_ptr<DemoWorkspace> workspace;
    };

    /// The demo's ApplicationConfig: every built-in feature on, Report Bug
    /// previewed instead of filed, help pointed at the demo End-User Help
    /// site (demo/help) on GitHub Pages, and, with a shared aIDE, Plugins
    /// from the folder "plugins" next to the executable. @p browser opens
    /// every other URL, e.g. Help Pages; nullptr means the system's default
    /// browser.
    [[nodiscard]] aide::ApplicationConfig demoConfig(
        aide::UrlLauncherPtr browser = nullptr);

    /// Builds the demo on top of @p app, which must have been constructed
    /// from demoConfig(): theme, central widget, settings pages, menus and
    /// the Services for the Plugins. The result must outlive the event loop
    /// and the Plugins: destroy it after @p app.
    [[nodiscard]] std::unique_ptr<DemoParts> setUpDemo(
        const aide::Application& app);

    /// Starts the Plugins of @p app, after setUpDemo() published the
    /// demo's Services.
    void startPlugins(aide::Application& app);

    /// Points the "System" theme's icon search path at the icon set matching
    /// the current OS color scheme. ("Demo Blue" is registered through
    /// demoConfig().)
    void addSystemIconSearchPath(const aide::Application& app);

    /// Keeps the "System" theme's icon search path in sync with the OS color
    /// scheme. The returned reactor must outlive the application event loop.
    [[nodiscard]] std::unique_ptr<ColorSchemeReactor> watchColorScheme(
        const aide::Application& app);

    /// Builds the central splitter (demo description + notification log) and
    /// installs it as the main window's central widget.
    void buildCentralWidget(const aide::Application& app);

    /// Registers the demo's Tool Windows (a Project view of @p workspace on
    /// the left) when Tool Windows are on.
    void registerToolWindows(const aide::Application& app,
                             DemoWorkspace& workspace);

    /// Registers the demo's example settings pages.
    void registerDemoSettingsPages(const aide::Application& app);

    /// Adds a "New project ..." entry to the File menu. The returned action
    /// is owned by the main window; the caller does not need to keep it alive.
    QAction* extendFileMenu(const aide::Application& app);

    /// Adds a checkable "Notification Log" toggle to the View menu, wired to
    /// persist visibility and splitter state via the demo's settings. The
    /// returned action is owned by the main window.
    QAction* addNotificationLogToggle(const aide::Application& app);

    /// Adds a "Demo" menu (before "Help") with a Notifications launcher
    /// action, and registers the demo notification groups it exercises. The
    /// returned action is owned by the main window.
    QAction* buildDemoMenu(const aide::Application& app);
} // namespace demo

#endif // DEMO_DEMO_SETUP_HPP
