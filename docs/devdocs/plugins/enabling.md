# Enabling Plugins

For client developers: turn on the plugin system, say where Plugins are installed and which of them run, and start them.

**Headers:** `aide/applicationconfig.hpp`, `aide/application.hpp`, `aide/pluginrecord.hpp`, `aide/pluginlistinterface.hpp`

---

## Turning the feature on

The plugin system is off unless you turn it on, so an application without Plugins is unaffected. It needs a [shared aIDE](index.md#plugins-need-a-shared-aide):

```cpp
#include <aide/application.hpp>
#include <aide/applicationconfig.hpp>
#include <aide/pluginrecord.hpp>

#include <MyApplicationPluginSdk/pluginsdkinfo.hpp> // generated, see Plugin SDK

int main(int argc, char* argv[])
{
    aide::Application::setOrganizationName("Example");
    aide::Application::setApplicationName("MyApplication");
    aide::Application::setApplicationDisplayName("My Application");

    // Outlives the Application: Plugins use its Services until they stop.
    DocumentModel documents;

    aide::ApplicationConfig config;
    config.setEnabled(aide::ApplicationConfig::Feature::Plugins, true)
          .addPluginLocation("plugins")
          .setPluginSdk(myapplication::pluginSdkInfo());

    aide::Application app(argc, argv, config);

    app.services().publish<myapplication::DocumentService>(documents);
    app.mainWindow()->show();

    for (const auto& plugin : app.startPlugins()) {
        // A Required Plugin that isn't running: plugin.displayName(), plugin.reason
    }
    return aide::Application::exec();
}
```

| Call | Why |
|------|-----|
| `setEnabled(Feature::Plugins, true)` | Off by default. With a static aIDE it logs a warning and stays off; `ApplicationConfig::isAvailable(Feature::Plugins)` tells which build you have |
| `addPluginLocation()` | There is no default [Install Location](#install-locations) |
| `setPluginSdk()` | Pass what your [Plugin SDK](plugin-sdk.md) generated. Without it no Plugin runs, and an error is logged |
| `app.services().publish<…>()` | Publish your [Services](services.md) before `startPlugins()` |
| `startPlugins()` | Loads and starts the Plugins. `[[nodiscard]]`: it returns the [Required Plugins](#which-plugins-run) that aren't running |

`Feature::PluginsSettingsPage` (on by default) adds the built-in [Plugins settings page](#the-plugins-settings-page); it takes effect only together with `Feature::Plugins`.

Set the application's display name before you construct `Application`: the notification about incompatible Plugins names your application by it.

---

## When Plugins start and stop

1. **Constructing `Application`** finds the Plugins in the Install Locations and reads their descriptors. None of their code runs yet, and their compatibility and your filter are checked here. Plugins are searched only at this point; a Plugin copied in later is found at the next start.
2. **You publish your Services**, and set up the main window.
3. **`startPlugins()`**, once, before `exec()`: it first handles [Crash Suspects](crash-recovery.md) from an earlier session, then loads and starts the enabled Plugins in dependency order, ties broken by Plugin ID. Call it after the main window is shown; it runs before the first paint, and a Plugin's Theme that is the user's saved choice applies as soon as the Plugin registers it.
4. **While the application runs**, the user enables and disables Plugins on the Plugins settings page. A disabled Plugin stops; its contributions are removed and its object is destroyed. An enabled one starts with a new object. Libraries stay loaded until the application exits ([ADR 0006](https://github.com/mrpilot2/aide/blob/main/docs/adr/0006-disabling-a-plugin-never-unloads-its-library.md)).
5. **On quit**, after the user confirmed closing (see [Close Checks](../fundamentals/application-lifecycle.md#close-checks)), Plugins stop on `QCoreApplication::aboutToQuit`, in exact reverse of their start order, while the main window and your Services still exist. If the event loop never ran, destroying `Application` stops them.

- A Plugin that can't be loaded, returns a failure from `start()` or throws is Failed, logged with the reason, and the others carry on. One notification lists all startup failures, together with Plugins whose required dependencies are missing, invalid, incompatible, the wrong version or failed. A Plugin whose dependency the user disabled isn't in it.
- If the event loop runs and `startPlugins()` wasn't called, a warning is logged. This includes the event loop of a dialog you show before it.
- aIDE calls Plugins on the GUI thread, one at a time, and logs how long each `start()` and `stop()` took. There is no time limit.

---

## Install Locations

An Install Location is a folder in which aIDE looks for Plugins, one folder per Plugin directly inside it:

```text
plugins/                       ← the Install Location
├── com.acme.charts/           ← one folder per Plugin; its name is a convention
│   ├── libcom.acme.charts.so  ← the Plugin, recognised by its embedded marker
│   └── libchartengine.so      ← a library it needs; other libraries are left alone
└── com.acme.core/
    └── libcom.acme.core.so
```

- `addPluginLocation(path)` takes an absolute path or one relative to the application's folder (`QCoreApplication::applicationDirPath()`). Call it once per location, in precedence order.
- A folder that doesn't exist is skipped, with a debug log. An empty or unresolvable path is ignored, with a warning.
- Libraries lying directly in an Install Location are ignored, with a log message. Two Plugins in one folder are both Invalid, naming both files; that usually means an update left an old library behind.
- The environment variable `AIDE_PLUGIN_LOCATIONS` adds folders **before** yours, for example for a Plugin author running a Plugin from its build folder. It holds paths separated like those in `PATH` (`:`, or `;` on Windows), relative ones again to the application's folder, and each one is logged at info level. Turn it off with `setPluginLocationsFromEnvironment(false)`, for example in a locked-down deployment.

The order matters when several locations hold a Plugin with the same Plugin ID:

- The first copy that is valid, compatible and accepted by your filter is used. The others are never loaded and not listed, only logged.
- If no copy is usable, the first one is listed with its reason.
- Two copies in the same Install Location are both Invalid, naming both folders; a usable copy in a later location is still used.

### Suggested Install Locations

aIDE has no default, because where Plugins belong depends on how you ship. A common setup has a location for the Plugins you ship yourself and one for those the user adds:

| Platform | Plugins you ship | Plugins the user adds |
|----------|------------------|-----------------------|
| Windows | `plugins` next to the executable | `%LOCALAPPDATA%\<Organization>\<Application>\plugins` |
| Linux | `../lib/<application>/plugins` relative to the executable (e.g. `/usr/lib/myapplication/plugins`) | `~/.local/share/<Organization>/<Application>/plugins` |
| macOS | `../PlugIns` inside the bundle (`Contents/PlugIns`) | `~/Library/Application Support/<Organization>/<Application>/plugins`, outside the bundle, see [macOS signing](#macos-signing-and-library-validation) |

`QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)` gives the per-user folder on every platform, once the organization and application names are set:

```cpp
const auto userPlugins =
    QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/plugins";

config.addPluginLocation(userPlugins)   // first: a user's update of a shipped Plugin wins
      .addPluginLocation("plugins");    // relative to the application's folder
```

Put the user's folder first if a user may update a Plugin you ship, and last if your shipped copy must always win. Plugins reach an Install Location by your installer, a package manager or a manual copy; aIDE has no "install Plugin" command. Tell your Plugin authors which folders you use (see [Plugin SDK](plugin-sdk.md#what-to-document-for-your-plugin-authors)).

### macOS signing and library validation

A notarised macOS application uses the hardened runtime, which turns on library validation: the process loads only libraries signed by Apple or with the **same Team ID** as the application. So:

- Plugins you sign with your own Team ID load without further steps. Ship them inside the bundle, in `Contents/PlugIns`, and sign them with the bundle.
- To load Plugins signed by other developers, your executable needs the entitlement `com.apple.security.cs.disable-library-validation`. Entitlements belong to the executable, so only you can add it, not aIDE or a Plugin:

    ```xml
    <!-- MyApplication.entitlements -->
    <key>com.apple.security.cs.disable-library-validation</key>
    <true/>
    ```

    Gatekeeper checks an application with this entitlement more strictly, and any library can then load into your process, so weigh it against the Plugins you want to allow.
- Third-party Plugins need an Install Location **outside** the signed bundle: adding files to a bundle after signing breaks its seal.

A Plugin that macOS refuses is Failed, and its reason is the system's text. aIDE doesn't recognise signing errors as such. See also [Limits](limits.md#macos-library-validation).

---

## Which Plugins run

A Plugin runs unless the user disabled it. Five calls change that:

```cpp
config.requirePlugin(aide::PluginId{"com.example.core"})
      .setPluginDisabledByDefault(aide::PluginId{"com.example.experimental"})
      .setPluginFilter([](const aide::PluginDescriptor& plugin) -> std::optional<QString> {
          if (isLicensed(plugin.id())) { return std::nullopt; }
          return QObject::tr("Not included in your license");
      })
      .setPluginGroupDisplayName("Build Tools", QObject::tr("Build Tools"));
```

| Call | Effect |
|------|--------|
| `requirePlugin(id)` | A Required Plugin runs whatever the user chose, and the user can't disable it; their saved choice is left as it is. Its required dependencies are required too, transitively. It wins over `setPluginDisabledByDefault()`, with a warning in the log. A missing Required Plugin is listed as missing, and `startPlugins()` returns every Required Plugin that isn't running, with the reason. Decide there whether your application can go on |
| `setCentralWidgetPlugin(id)` | Makes the Plugin the Central Widget Plugin: a Required Plugin that can set the main window's central widget, for an application built from Plugins. One Plugin at most; a later call names another one. See [The central widget](plugin-context.md#the-central-widget) |
| `setPluginDisabledByDefault(id)` | The Plugin runs only once the user enables it |
| `setPluginFilter(fn)` | Called while `Application` is constructed, for each Plugin that is valid and compatible, before any of its code runs. If it returns a reason, the Plugin is Incompatible with that reason. Refusing a Required Plugin is a bug in your application: it is logged as an error and ignored |
| `setPluginGroupDisplayName(group, name)` | The translated name of a Plugin Group, which Plugins give in English in their `plugin.json` |

A malformed Plugin ID is ignored, with a warning in the log.

Only the choices the user actually made are saved, as `PluginChoices/<Plugin ID> = true|false` in the versionable settings, separate from the Plugin's own `Plugins/<Plugin ID>/…`. So every Plugin the user hasn't touched follows your current configuration, also after you change a default in a new release. An Enabled Choice is kept while the Plugin is missing, incompatible or failed, and so are the Plugin's settings, shortcuts and Tool Window placement.

There is no API to enable or disable Plugins from code: that is the user's decision, on the Plugins settings page.

---

## Reading the Plugin States

`app.plugins()` is a read-only list of every Plugin found, and of the Required Plugins that are missing, with a signal for changes. It is filled when `Application` is constructed:

```cpp
#include <aide/pluginlistinterface.hpp>

QObject::connect(&app.plugins(), &aide::PluginListInterface::pluginStateChanged,
                 &app, [&app](const aide::PluginId& id) {
                     const auto plugin = app.plugins().plugin(id);
                     if (plugin && plugin->state == aide::PluginState::Failed) {
                         showProblem(plugin->displayName(), plugin->reason);
                     }
                 });
```

Each `aide::PluginRecord` has:

| Member | Meaning |
|--------|---------|
| `descriptor` | The Plugin Descriptor; for a missing Plugin only its ID, for an Invalid one possibly incomplete |
| `state` | The [Plugin State](index.md#plugin-states) |
| `reason`, `details` | Why it doesn't run, for the user, and the further reasons why it is Invalid or Incompatible |
| `enabled` | The user's Enabled Choice, or your default if they made none |
| `required`, `requiredBy` | Whether it is a Required Plugin, and the Required Plugins that need it if you don't require it yourself |
| `restartRequired` | A changed Enabled Choice takes effect only after a restart |
| `libraryPath` | Empty if it is missing |
| `displayName()` | Its name; the file name if it has none, the Plugin ID if it is missing |

`plugins()` is sorted by Plugin ID; `plugin(id)` looks one up. Missing Plugins that aren't required aren't listed. GUI thread only.

---

## The Plugins settings page

With `Feature::Plugins` on, the Settings dialog has a built-in **Plugins** page, unless you turn off `Feature::PluginsSettingsPage`. It lists what `app.plugins()` lists and updates on `pluginStateChanged()`:

- **Needs attention** first: Plugins that are Failed, Invalid or Incompatible, missing Required Plugins, and Plugins that don't run for another reason than being disabled.
- Then the Plugin Groups in alphabetical order, under the names you set with `setPluginGroupDisplayName()`, and **Other** last for Plugins without a group.
- Each row has a check box with the Enabled Choice, the name, version and vendor, a line with its Plugin State coloured by the Theme's severity tokens, and tags: "Required by the application" or "Required by …" for Required Plugins, whose check box is checked and visibly disabled, "changed, not applied" and "restart required".
- A detail pane shows the selected Plugin's Plugin State and reason, description, version, vendor, group, Plugin ID, dependencies with their states, the Plugins that use it, its project and docs links (opened through your [URL launcher](../fundamentals/application-config.md#overriding-the-url-launcher)), copyright, license and library path.
- The page's own search filters by name, Plugin ID, vendor, group, description and library file; the dialog's search finds the page by Plugin names.

The user's choices stay pending until **Apply** or **OK**; **Cancel** discards them. Disabling a Plugin whose running dependents stop too, or enabling one with disabled dependencies, asks first. At Apply, aIDE saves the choices and stops and starts the affected Plugins, dependents first. It is all or nothing: if one of them declares `"requiresRestart": true`, or its `cannotStopReason()` returns a reason, nothing stops or starts now, and the Plugins are marked "restart required" until the next start or until the user switches the choices back.

### Restarting

aIDE never restarts your application. A warning banner names the Plugins that need a restart; to offer **Restart Now** in it, pass a function that restarts:

```cpp
config.setRestartFunction([] {
    QProcess::startDetached(QCoreApplication::applicationFilePath(),
                            QCoreApplication::arguments().mid(1));
    QCoreApplication::quit();
});
```

### Help

The page's Help Topic is `plugins`. aIDE ships the End-User Help page `plugins.md` for it, which also covers the Plugin States, the restart banner, the crash dialog and Start Without Plugins; include it in your help site (see [Building the Help Site](../help/help-site.md)). The topic is declared only while the page exists, so an application without it needs no page for `plugins`.

---

## Next steps

- Offer your application's functionality to Plugins: [Services](services.md).
- Build the package your Plugin authors use: [Plugin SDK](plugin-sdk.md).
- Decide how your application recovers from a crashing Plugin: [Crash Recovery](crash-recovery.md).
