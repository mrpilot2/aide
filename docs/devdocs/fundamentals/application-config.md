# ApplicationConfig

`ApplicationConfig` is a consumer-facing set of feature toggles handed to `aide::Application` (or `ApplicationBuilder`) at construction time. It declares which of aIDE's built-in features the application uses.

**Header:** `aide/applicationconfig.hpp`

Every feature defaults to enabled, so a zero-configuration application behaves exactly like plain aIDE — with four exceptions (see below) that default to disabled.

---

## Passing a config at construction

```cpp
aide::ApplicationConfig config;
config.setEnabled(aide::ApplicationConfig::Feature::ShowLogInFileManagerAction, true);

const aide::Application app(argc, argv, config);
```

`setEnabled()` returns `*this`, so calls chain fluently:

```cpp
aide::ApplicationConfig config;
config.setEnabled(aide::ApplicationConfig::Feature::ReportBugAction, true)
      .setEnabled(aide::ApplicationConfig::Feature::ViewFullscreenAction, false);
```

The active config is readable back via `app.config()`.

---

## Available features

| `Feature` | Default | Description |
|---|---|---|
| `ViewFullscreenAction` | enabled | View menu with a checkable Full Screen action bound to F11; without the feature aIDE creates no View menu |
| `ShowLogInFileManagerAction` | **disabled** | Help → "Show Log in \<File Manager\>" action |
| `ReportBugAction` | **disabled** | Help → "Report Bug in aIDE" action |
| `Help` | enabled | Web-based End-User Help; only active once a Help Base URL is set (see [Help API](../help/index.md)) |
| `ToolWindows` | **disabled** | The main window hosts a docking layout for Tool Windows around the central widget; needs the Tool Windows build component |
| `Plugins` | **disabled** | `Application::startPlugins()` loads and starts the Plugins found in the Install Locations; needs a shared aIDE (see [Plugins](#plugins)) |
| `PluginsSettingsPage` | enabled | The built-in Plugins page of the Settings dialog, which lists every Plugin with its Plugin State; only with `Plugins` on (see [The Plugins settings page](#the-plugins-settings-page)) |

`ShowLogInFileManagerAction` and `ReportBugAction` default to disabled because they expose concepts (the log file location, aIDE's own issue tracker) that end users of most aIDE-based applications have no reason to know about. Enable them for developer-facing tools.

```cpp
[[nodiscard]] bool isEnabled(Feature feature) const;
```

`isEnabled()` returns the consumer's override if one was set via `setEnabled()`, otherwise the feature's built-in default.

`ToolWindows` defaults to disabled so existing applications keep their main window unchanged. It is only available when aIDE was built with the Tool Windows component (`AIDE_ENABLE_TOOL_WINDOWS`, see [Installation](../getting-started/installation.md#tool-windows-component)). In a build without it, `setEnabled(Feature::ToolWindows, true)` logs a warning and `isEnabled()` stays `false`:

```cpp
[[nodiscard]] static bool isAvailable(Feature feature);
```

`isAvailable()` tells whether the build provides a feature at all; only `ToolWindows` and `Plugins` depend on the build. With `ToolWindows` on, `setCentralWidget()` and Banners work as before: call `setCentralWidget()` through `MainWindowInterface` (as `Application::mainWindow()` returns it), which puts your widget into the central area of the docking layout. Calling `QMainWindow::setCentralWidget()` through a `QMainWindow` pointer would replace the docking layout itself.

---

## Plugins

A Plugin is a separately built shared library that adds to your application at run time. Plugins need aIDE built as shared libraries (`BUILD_SHARED_LIBS=ON`); with a static aIDE, enabling `Feature::Plugins` logs a warning and the application runs without Plugins.

```cpp
#include <aide/pluginrecord.hpp>

aide::ApplicationConfig config;
config.setEnabled(aide::ApplicationConfig::Feature::Plugins, true)
      .addPluginLocation("plugins")
      .setPluginSdk(myapplication::pluginSdkInfo()); // see "Plugin SDK" below

aide::Application app(argc, argv, config);
app.mainWindow()->show();
for (const auto& plugin : app.startPlugins()) {
    // A Required Plugin that isn't running, see "Which Plugins run" below.
}
return aide::Application::exec();
```

See [Application Lifecycle](application-lifecycle.md#plugins) for when Plugins start and stop, and how to read their states.

### Install Locations

An Install Location is an absolute path or relative to the application's folder. aIDE looks for one folder per Plugin directly inside it. There is no default Install Location; a folder that doesn't exist is skipped, and an empty path is ignored with a warning in the log.

The environment variable `AIDE_PLUGIN_LOCATIONS` adds folders before yours, for example to run a Plugin from its build folder. It takes several paths separated like those in `PATH` (`:`, or `;` on Windows), and each one is logged. Relative paths are relative to the application's folder here too. Turn it off with `setPluginLocationsFromEnvironment(false)`.

The order of the Install Locations matters when several hold a Plugin with the same Plugin ID:

- The first copy that is valid, compatible and accepted by your filter is used. The others are never loaded or listed, only logged.
- If no copy is usable, the first one is listed with the reason.
- Two copies in the same Install Location are both invalid; a usable copy in a later one is still used.

### Which Plugins run

A Plugin runs unless the user disabled it. Only choices the user made are saved, as `PluginChoices/<Plugin ID>` in the versionable settings, so all other Plugins follow your current configuration:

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
| `requirePlugin()` | A Required Plugin runs whatever the user chose; their choice is kept. It wins over `setPluginDisabledByDefault()`, with a warning in the log. `startPlugins()` returns the Required Plugins that aren't running, with the reasons |
| `setPluginDisabledByDefault()` | The Plugin runs only once the user enables it |
| `setPluginFilter()` | Called for each valid, compatible Plugin before any of its code runs. If it returns a reason, the Plugin is incompatible, with that reason. Refusing a Required Plugin is logged as an error and ignored |
| `setPluginGroupDisplayName()` | The translated name of a Plugin Group, which Plugins give in English |

A malformed Plugin ID is ignored with a warning in the log.

### Plugin SDK

Plugins are built against your application's Plugin SDK: a CMake package with the headers of your Services, your application ID and your Plugin API Version. One call creates it:

```cmake
project(MyApplication VERSION 2.3.1)

aide_add_plugin_sdk(
  PluginSdk
  NAMESPACE MyApplication::
  PACKAGE MyApplicationPluginSdk
  APPLICATION_ID com.example.myapplication
  PLUGIN_API_VERSION 4
  HEADERS
    BASE_DIRS include
    FILES include/myapplication/documentservice.hpp
  LIBRARIES myapplication_services
)
target_link_libraries(myapplication PRIVATE MyApplication::PluginSdk)
```

| Argument | Meaning |
|----------|---------|
| `NAMESPACE`, `PACKAGE` | The target is `MyApplication::PluginSdk`, found with `find_package(MyApplicationPluginSdk)` |
| `APPLICATION_ID` | Identifies your application. Same syntax as a Plugin ID: at least two segments of `a-z`, `0-9`, `_` and `-`, separated by dots |
| `PLUGIN_API_VERSION` | The version of what you offer to Plugins; `PROJECT_VERSION` by default. Compared as a text, so `4` and `4.0` differ. Change it whenever existing Plugins must be rebuilt |
| `HEADERS` | The headers of your Services, given like a file set in `target_sources()` |
| `LIBRARIES` | Shared libraries of your project that the Services need. They are installed and exported with the Plugin SDK, so don't export them elsewhere |

Link the target to your application too, so that both sides use the same headers. The generated header `<MyApplicationPluginSdk/pluginsdkinfo.hpp>` defines `pluginSdkInfo()` in the C++ namespace `myapplication`, which is `NAMESPACE` in lower case. Pass its result to `setPluginSdk()`: without it no Plugin runs, and an error is logged.

Installing your project installs the package. Its version is your `PROJECT_VERSION`, and only that exact version is compatible. It requires exactly the aIDE you built with and brings `aide_add_plugin()`, `aide_install_plugin()` and the [Plugin Test Host](#testing-a-plugin), so it is usually all a Plugin author has to find. Only if your `LIBRARIES` publicly link something else than aIDE, `Qt6::Core` and `Qt6::Widgets`, for example `Qt6::Network`, must the author find that before your package.

Use a `PROJECT_VERSION` of at most three parts: CMake ignores a fourth one when it compares the versions of packages.

### Writing a Plugin

A Plugin implements `aide::PluginInterface` (`aide/plugininterface.hpp`), describes itself in a `plugin.json`, and is built with `aide_add_plugin()`:

```json
{
  "id": "com.acme.myplugin",
  "name": "My Plugin",
  "version": "1.0.0",
  "vendor": "Acme"
}
```

```cmake
find_package(MyApplicationPluginSdk 2.3.1 REQUIRED)

aide_add_plugin(
  myplugin
  SDK MyApplication::PluginSdk
  DESCRIPTOR plugin.json
  CLASS acme::MyPlugin
  HEADER myplugin.hpp
  SOURCES myplugin.cpp
)
```

```cpp
// myplugin.hpp
#include <aide/plugininterface.hpp>

namespace acme
{
    class MyPlugin : public aide::PluginInterface
    {
    public:
        aide::PluginStartResult start(aide::PluginContext& context) override;
        void stop() override;
    };
} // namespace acme
```

`start()` returns `aide::PluginStartResult::success()`, or `failure(reason)` with a text for the user. The [Plugin Context](#plugin-context) gives the Plugin access to your application and stays valid until `stop()` returns.

The library is written to `${CMAKE_BINARY_DIR}/plugins/<Plugin ID>/`, so `${CMAKE_BINARY_DIR}/plugins` works as an Install Location during development. `OUTPUT_DIRECTORY <directory>` writes it to `<directory>/<Plugin ID>/` instead, for example next to the application's executable, as the demo does with its Sample plugin.

#### Translations

A Plugin ships its own translations in its library. Pass its Qt Linguist files as `TS_FILES`, each named after the Plugin ID and a language, else the configuration stops with an error:

```cmake
aide_add_plugin(
  myplugin
  # ... as above
  TS_FILES translations/com.acme.myplugin_de.ts translations/com.acme.myplugin_fr.ts
)
```

They are compiled under `:/aide/plugins/<Plugin ID>/translations/` through `qt_add_translations()`, which needs Qt's LinguistTools and creates its usual lupdate target to update the files from your sources. aIDE installs the translations for the application's language after loading the library, before `start()`, and removes them once the Plugin object is destroyed after `stop()` or a failed `start()`. The language follows aIDE's: if the Plugin lacks it, its texts stay English, without a message. The Plugin's languages aren't offered as languages of the application.

### Plugin Context

`start()` receives an `aide::PluginContext` (`aide/plugincontext.hpp`), through which the Plugin does everything that concerns your application. Reaching the `Application` through `qApp` instead is not supported.

```cpp
aide::PluginStartResult MyPlugin::start(aide::PluginContext& context)
{
    // m_open is a QAction member of the Plugin.
    const auto open  = context.makeId("open-model");
    const auto tools = context.makeId("tools");
    context.actions().registerAction(&m_open, open, "Opens a model",
                                     {QKeySequence(Qt::CTRL | Qt::Key_M)});
    context.menus().addSubmenu(CONSTANTS().MENU_FILE, tools, tr("CAD"),
                               CONSTANTS().FILE_QUIT);
    context.menus().addActionToMenu(tools, open);
    context.toolWindows().registerToolWindow(
        aide::ToolWindowDescriptor{context.makeId("parts"), tr("Parts")},
        [] { return new PartsView; });

    const auto unit = context.versionableSettings().value(
        aide::HierarchicalId("unit"), "mm");
    context.logger()->info("Using {}", unit.toString().toStdString());
    return aide::PluginStartResult::success();
}
```

| Function | Gives the Plugin |
|----------|------------------|
| `descriptor()` | Its own Plugin Descriptor |
| `makeId()` | IDs that start with its Plugin ID |
| `actions()` | Registering its actions, see [Action Registry](../core/action-registry.md) |
| `menus()` | Adding actions, separators and its own submenus to any menu, see [Extending an existing menu](../core/action-registry.md#extending-an-existing-menu) |
| `toolWindows()` | Registering, showing and hiding its [Tool Windows](../ui/tool-windows.md) |
| `settingsPages()` | Adding [settings pages](../core/settings/adding-settings-pages.md) and removing its own |
| `notifications()` | Registering its [Notification Groups](../core/notifications.md) and posting to them |
| `banners()` | Showing Banners above the central widget |
| `appearance()` | Adding [Themes, Client Tokens and style sheets](../core/themes.md), and reading the active appearance |
| `closeChecks()` | Registering [Close Checks](application-lifecycle.md#close-checks), which run before the application's own |
| `services()` | Finding the [Services](application-lifecycle.md#services) of your application and of other Plugins, and publishing its own during `start()` |
| `declareHelpTopic(id)` | Declaring its [Help Topics](../help/index.md#plugin-help-topics) `<Plugin ID>/<rest>` |
| `logger()`, `logger(name)` | The logger `<Plugin ID>`, and loggers `<Plugin ID>.<name>` for its parts |
| `versionableSettings()`, `unversionableSettings()` | Its own part `Plugins/<Plugin ID>` of [both stores](../core/settings/settings-interface.md#the-two-settings-stores) |
| `dialogParent()` | The parent for its dialogs |

- After `stop()` or a failed `start()`, and before it destroys the Plugin object, aIDE removes what the Plugin added. The Plugin still owns its `QAction`s. The user's choices are kept.

  | Contribution | On removal |
  |--------------|------------|
  | Actions | Removed from the registry, menus and toolbars; shortcuts the user changed are kept |
  | Menu entries | Removed |
  | Tool Windows | Closed, content, title actions and options menu entries destroyed; place kept |
  | Settings pages | Removed, also from an open Settings dialog |
  | Notification Groups | Removed from the Notifications page; the user's choices are kept. Their notifications stay in the log without their buttons; their balloons are closed |
  | Banners | Closed |
  | Themes, Client Tokens, style sheets | Removed, and the appearance applied once. An active Theme of the Plugin falls back to System; the user's saved choice applies again when the Plugin runs again |
  | Declared Help Topics | Removed; the Plugin's topics no longer open on its help site |
  | Services | Withdrawn, after everything else |
- The Plugin cleans up what aIDE can't see: its threads, timers, connections and own windows.
- The first level of the IDs of actions, submenus, Tool Windows and Notification Groups must be the Plugin ID. Others are refused and logged as errors. So is changing or removing what others added. Settings page groups and Theme names are free, but the first registration keeps a settings page group, a Theme name or a token name: the Plugin's call then returns `false` and logs an error naming the Plugin, which keeps running. A Plugin posts only to the Notification Groups it registered.
- What a Plugin adds to the appearance in `start()` is applied once, when `start()` returns; a Theme of the Plugin that is the user's saved choice becomes active then.
- The Plugin Context leaves out what only your application and the user decide: replacing the central widget, switching the active Theme or font, changing shortcuts of existing actions, Do Not Disturb, clearing the notification log, and applying or editing Tool Window Layouts.
- The Plugin can add and remove things from `start()` until `stop()` returns, on the GUI thread only. Loggers work on every thread, also after `stop()`.
- `actions()`, `menus()`, `toolWindows()`, `notifications()`, `banners()` and `appearance()` return the interfaces `ActionContributionsInterface`, `MenuContributionsInterface`, `ToolWindowContributionsInterface`, `NotificationContributionsInterface`, `BannerContributionsInterface` and `AppearanceContributionsInterface`. `ActionRegistryInterface`, `ToolWindowManagerInterface`, `NotificationManagerInterface`, `MainWindowInterface` and `AppearanceManager` extend them, so a helper function that takes one of them works for your application and for Plugins. `settingsPages()` returns a `SettingsPageContributionsInterface`, whose `addPage()` returns `false` where `SettingsPageRegistry::addPage()` throws.

### Installing a Plugin

```cmake
aide_install_plugin(
  myplugin
  DESTINATION plugins
  LIBRARIES myplugin_engine
)
```

This installs the Plugin into `plugins/<Plugin ID>/`, so `plugins` is the Install Location; a relative one is below the install prefix. `LIBRARIES` are shared libraries of your project that the Plugin needs. They are installed next to it.

A Plugin finds the libraries in its own folder on every platform, and that folder isn't searched for anything else in the process:

| Platform | How |
|----------|-----|
| Linux, macOS | `aide_install_plugin()` sets the run path of the Plugin and its `LIBRARIES` to their own folder (`$ORIGIN`, `@loader_path`), and on macOS their install names to `@rpath/…` |
| Windows | aIDE searches the Plugin's folder while it loads the Plugin. In the build folder, put the DLLs next to the Plugin yourself, for example with `RUNTIME_OUTPUT_DIRECTORY` |

- Install prebuilt libraries into the same folder with `install(FILES)`. `aide_install_plugin()` doesn't collect what else the Plugin needs.
- Never bring Qt, aIDE, spdlog or fmt: Plugins use the application's copies. `aide_install_plugin()` refuses them as `LIBRARIES`, and the application logs a warning if it finds one in a Plugin's folder.
- If the application or another Plugin has already loaded a library of the same name, yours may not be used, whatever its version. Link libraries statically, with hidden symbols, where you can.

A Plugin that the system can't load, because a library is missing or macOS refuses its signature, has failed, and its reason is the system's text. Windows doesn't name the missing library.

### Testing a Plugin

The Plugin Test Host starts real Plugins in automated tests, against your stand-ins for the application's Services. It is the class `aide::PluginTestHost` (`aide/plugintesthost.hpp`) in the library `Aide::AidePluginTesting`, which doesn't depend on a test framework. Plugin authors use it with the Plugin SDK package, and clients use it to test their Required Plugins and Services.

```cmake
add_executable(myplugin_test myplugin_test.cpp)
aide_add_plugin_test(myplugin_test PLUGINS myplugin)
# Register it with your test framework, e.g. catch_discover_tests(myplugin_test).
```

`aide_add_plugin_test()` links the Plugin Test Host and the Plugins' Plugin SDKs, builds the Plugins first, and defines `aide::pluginsUnderTest()` in the test: the folders `aide_add_plugin()` wrote the Plugins to.

```cpp
#include <aide/application.hpp>
#include <aide/plugintesthost.hpp>
#include <aide/servicepublisherinterface.hpp>
#include <MyApplicationPluginSdk/pluginsdkinfo.hpp>

FakeDocumentService documents;
aide::PluginTestHost host{aide::pluginsUnderTest(), myapplication::pluginSdkInfo()};
host.services().publish<myapplication::DocumentService>(documents);

auto missing = host.startPlugins();   // the Required Plugins that aren't running
check(host.pluginState(aide::PluginId{"com.acme.myplugin"}) == aide::PluginState::Running);
check(host.application().actionRegistry()->action(aide::HierarchicalId("com.acme.myplugin")("open")));
check(host.declaredHelpTopics(aide::PluginId{"com.acme.myplugin"}) == expectedTopics);
```

The host builds an `Application` with `Feature::Plugins` on, copies the Plugins under test into a temporary Install Location of its own, and ignores `AIDE_PLUGIN_LOCATIONS`, so no other Plugin of your build runs. Pass an `ApplicationConfig` as the third argument for your rules, such as `requirePlugin()`. Your contributions are in the registries of `application()`, and `declaredHelpTopics(PluginId)` lists the Help Topics that open on the Plugin's own help site, so you can check each one has a Help Page. Destroying the host stops the Plugins.

The host is a `QApplication`, so a process has one at a time, on the main thread. It sets up the process for tests: the `offscreen` platform unless `QT_QPA_PLATFORM` is set, an organization name if none is set, and every `QSettings` of the process in its temporary folder in `QSettings::IniFormat`, so each host starts without stored settings and your tests never touch the user's. It deletes the folder when it is destroyed, except on Windows, where the Plugins' libraries stay loaded until the process exits.

### Plugin Descriptor

`plugin.json` is a JSON object whose values are texts, except `dependencies` and `requiresRestart`:

| Field | Required | Rule |
|-------|----------|------|
| `id` | yes | The Plugin ID: at least two segments of `a-z`, `0-9`, `_` and `-`, separated by dots. Never change it once the Plugin is published. The prefix `aide.` is reserved |
| `name` | yes | In English; translatable |
| `version` | yes | `major.minor.patch`, only numbers. If you leave it out, `aide_add_plugin()` uses your `PROJECT_VERSION` |
| `vendor` | yes | |
| `description` | no | In English; translatable |
| `group` | no | The Plugin Group, in English |
| `projectUrl`, `docsUrl` | no | `http` or `https` |
| `helpBaseUrl` | no | `http` or `https` without `?` or `#`: the Plugin's help site, see [Plugin Help Topics](../help/index.md#plugin-help-topics) |
| `copyright`, `license` | no | Preferably an SPDX identifier for `license` |
| `dependencies` | no | The Plugins it needs, see [Plugin Dependencies](#plugin-dependencies) |
| `requiresRestart` | no | `true` if enabling or disabling the Plugin takes effect only after a restart, see [The Plugins settings page](#the-plugins-settings-page) |

A URL must not have a user name, and characters such as spaces must be percent-encoded.

Translations are further fields with the language in brackets, such as `"name[de]"` or `"description[pt_BR]"`. `aide::PluginDescriptor` returns the text in the application's language, and the untranslated one if there is none.

`aide_add_plugin()` checks the file when CMake configures your project, and again whenever the file changes. Anything missing, malformed or unknown is an error. The application reads the descriptor from the library without running the Plugin, and is more lenient:

| Problem | What the application does |
|---------|---------------------------|
| A required field is missing or malformed | The Plugin is invalid: none of its code runs, and the log has the reason |
| An optional field is malformed | Ignores the field and logs a warning |
| A field is unknown | Ignores the field and logs it at debug level |
| The descriptor was written in a newer format than this aIDE knows | The Plugin is incompatible |

#### Plugin Dependencies

`dependencies` lists the Plugins that a Plugin needs, by Plugin ID:

```json
"dependencies": [
  { "id": "com.acme.core", "version": "1.2.0" },
  { "id": "com.acme.charts", "optional": true }
]
```

- `version` asks for the same major version and at least that one, here 1.2.0 up to, but not including, 2.0.0. Without it any version will do.
- A Plugin runs only while its required dependencies run. Otherwise it isn't loaded, and it is Not running with a reason that names the dependency, such as "Needs Acme Core ≥ 1.2.0, found 1.1.0". Its Enabled Choice stays as it is.
- With `"optional": true` the Plugin runs without the dependency too. If the dependency runs and has a version in the range, it starts first; otherwise the Plugin starts without it, and an out-of-range version is logged.
- A Plugin finds the Services of the other Plugins only if it depends on them. Without a dependency `find()` returns `nullptr`, and the log names the dependency to declare.
- `aide_add_plugin()` refuses a malformed entry, a dependency of a Plugin on itself and a Plugin ID listed twice. The application treats them as a malformed required field, and ignores unknown fields of an entry.
- Dependency cycles, optional dependencies included, make every Plugin in the cycle Failed, with the cycle as the reason. A disabled Plugin is in no cycle: its dependents don't start, or start without it if it is optional.
- The required dependencies of a [Required Plugin](#which-plugins-run) are required too, transitively, and record which Required Plugins need them in `PluginRecord::requiredBy`. Optional ones aren't.

Each Plugin needs a folder of its own directly inside an Install Location; the folder's name doesn't matter. Other libraries in that folder are left alone, but two Plugins in one folder are both invalid, which usually means that an update left an old library behind. Libraries that lie directly in the Install Location are ignored with a warning in the log.

### Compatibility

aIDE and Plugins share C++ types, so a Plugin only runs in the application it was built for, with an aIDE that was built the same way. `aide_add_plugin()` records what the Plugin SDK declares and what your aIDE was built with in the Plugin; you never enter these values yourself:

| Must be equal | Notes |
|---------------|-------|
| Application ID | From the Plugin SDK |
| Plugin API Version | From the Plugin SDK |
| aIDE version | The git revision is only shown |
| Qt version | Including the patch version. `aide_add_plugin()` stops with an error if it finds another Qt than aIDE was built with |
| spdlog and fmt versions | |
| C++ ABI, standard library and its layout settings (`_GLIBCXX_USE_CXX11_ABI`, `_GLIBCXX_DEBUG`, `_LIBCPP_ABI_VERSION`) | The compiler and its version are only shown |
| MSVC runtime and `_ITERATOR_DEBUG_LEVEL` | MSVC only: a Debug Plugin doesn't run in a Release application |

A Plugin compiled with other settings than aIDE fails to build, with a message that names the difference (`aIDE was built with _GLIBCXX_DEBUG 0`).

The application compares the recorded values before it loads a Plugin. If they differ or are missing, the Plugin is incompatible: none of its code runs, the log names every difference with the expected and the found value, and one notification lists all incompatible Plugins with a plain reason, such as "Built for MyApplication plugin API 3, this version needs 4". It names your application by its display name, so set that before you construct `Application`. The notification appears again only when other Plugins are incompatible. There is no way to load an incompatible Plugin anyway; rebuild it against the application's Plugin SDK.

---

### The Plugins settings page

With `Feature::Plugins` on, the Settings dialog has a built-in **Plugins** page, unless you turn off `Feature::PluginsSettingsPage`. It lists every Plugin that `app.plugins()` lists, and updates on `pluginStateChanged()`:

- **Needs attention** first: Plugins that are Failed, Invalid or Incompatible, Required Plugins that are missing, and Plugins that aren't running for a reason other than being disabled.
- Then the Plugin Groups in alphabetical order, under the names you gave with `setPluginGroupDisplayName()`, and **Other** last for Plugins without a group.
- Each row shows a check box with the Enabled Choice, the name, version and vendor, the status coloured by the Theme's severity tokens, and tags: "Required by …" for Required Plugins, whose check box is checked and disabled, "changed, not applied" and "restart required".
- A detail pane shows the selected Plugin's status, description, version, vendor, group, Plugin ID, dependencies with their states, the Plugins that use it, its project and docs links (opened through your [URL launcher](#overriding-the-url-launcher)), copyright, license and library path.
- The page's own search filters by name, Plugin ID, vendor, group, description and library file; the dialog's search finds the page by Plugin names.

The user's choices stay pending until **Apply** or **OK**; **Cancel** discards them. Disabling a Plugin whose running dependents stop too, or enabling one with disabled dependencies, asks first. At Apply, aIDE saves the choices and stops and starts the affected Plugins, dependents first; a Plugin whose Optional Dependency starts or stops restarts. It is all or nothing: if one of the affected Plugins declares `"requiresRestart": true` in its `plugin.json`, or its `cannotStopReason()` returns a reason, nothing stops or starts, and the Plugins are marked "restart required" until the next start or until the user switches the choices back.

A warning banner names the Plugins that need a restart. aIDE never restarts the application. To offer **Restart Now** in that banner, pass a function that restarts it:

```cpp
config.setRestartFunction([] {
    QProcess::startDetached(QCoreApplication::applicationFilePath(),
                            QCoreApplication::arguments().mid(1));
    QCoreApplication::quit();
});
```

Its Help Topic is `plugins`, and aIDE ships the End-User Help page `plugins.md` for it (see [Building the Help Site](../help/help-site.md)). The topic is declared only while the page exists, so an application without it needs no stub for `plugins`.

### Crash recovery

While aIDE runs a Plugin's code (loading its library and creating the plugin object, `start()`, `cannotStopReason()`, `stop()` and destroying the object), a marker file names the Plugin. If the application ends during such a call, because it crashed or was killed, the marker stays behind, and the next `startPlugins()` names that Plugin as Crash Suspect before it loads any Plugin. By default a dialog asks the user, for each suspect:

| Choice | Effect |
|--------|--------|
| **Disable** (default) | Saved as the user's Enabled Choice |
| **Skip this time** | Not started in this session: "Not running — Skipped after a crash"; Plugins that need it don't run either |
| **Keep enabled** | Starts as usual |

A Required Plugin can only be skipped (the default) or kept; a skipped one is among the Plugins `startPlugins()` returns. Nothing but **Disable** is saved, and aIDE keeps no crash history. aIDE asks nothing about a Plugin that is no longer installed, and only logs a crash of another version than the installed one. Crashes in a Plugin's slots, timers or threads aren't attributed to it, because aIDE isn't calling into the Plugin then.

The dialog's **Help** button opens the section `crash-recovery` of the Help Topic `plugins`, when help is available and the Plugins page exists. To decide yourself, for example in your own dialog, set a crash recovery handler. It receives every suspect with its Plugin ID, name, version, entry point, time and whether it is required, and returns one `aide::CrashDecision` per suspect:

```cpp
#include <aide/crashsuspect.hpp>

config.setCrashRecoveryHandler([](const std::vector<aide::CrashSuspect>& suspects) {
    return std::vector<aide::CrashDecision>(suspects.size(),
                                            aide::CrashDecision::SkipThisTime);
});
```

A missing decision counts as the default; `Disable` for a Required Plugin counts as `SkipThisTime`. If the handler throws, the defaults apply and an error is logged.

The markers are in `<AppLocalDataLocation>/plugin-markers/`. While aIDE runs a Plugin's code, `<pid>.json` holds one JSON object, for example `{"pluginId": "com.acme.charts", "version": "1.2.0", "entryPoint": "start", "time": "2026-12-30T10:00:00.000Z"}`, with the entry points `load`, `start`, `cannotStopReason` and `stop`. From its first call into a Plugin on, the process holds `<pid>.lock` with a `QLockFile`; a clean exit removes both files. A crash handler of your own may read the marker of the crashed process to name the Plugin in its report, but must leave the file in place, so that the next start can ask about it.

### Start Without Plugins

When a Plugin keeps the application from starting at all, Start Without Plugins helps: no Plugin is loaded, Required Plugins included. Offer it through an option of your own, since aIDE reads no command-line arguments:

```cpp
if (QCoreApplication::arguments().contains("--no-plugins")) {
    config.setStartWithoutPlugins(true);
}
```

The environment variable `AIDE_DISABLE_PLUGINS=1` does the same, whatever you set. `startPlugins()` then returns the Required Plugins with the reason "Started without plugins", no Enabled Choice changes, and stale crash markers are deleted without asking. The Plugins page shows a banner, and the choices the user changes there are marked "restart required".

## Overriding the URL launcher

`ReportBugAction` (and any other feature that opens a URL) uses an OS-backed launcher by default. Substitute your own:

```cpp
class MyUrlLauncher : public aide::UrlLauncherInterface
{
public:
    bool openUrl(const std::string& url) const override
    {
        // custom handling, e.g. routing through an embedded browser
        return true;
    }
};

aide::ApplicationConfig config;
config.setUrlLauncher(std::make_shared<MyUrlLauncher>());
```

`urlLauncher()` returns `nullptr` if no override was set, in which case callers fall back to the default OS-backed launcher.

---

## Help

Help opens Help Pages from the client's own web help in the browser. It is **active** only when `Feature::Help` is enabled (the default) **and** a Help Base URL is set:

```cpp
aide::ApplicationConfig config;
config.setHelpBaseUrl(QUrl("https://example.com/help"))
      .remapHelpTopic(aide::HelpTopicId{"keymap"}, aide::HelpTopicId{"shortcuts"})
      .disableHelpTopic(aide::HelpTopicId{"notifications"})
      .declareHelpTopic(aide::HelpTopicId{"workspace"});
```

The help calls on `ApplicationConfig` are `setHelpBaseUrl()` / `helpBaseUrl()`, `remapHelpTopic()` / `remappedHelpTopic()`, `disableHelpTopic()` / `isHelpTopicDisabled()` and `declareHelpTopic()` / `declaredWidgetHelpTopics()`. Their rules, together with Help Topic IDs, settings page and widget topics and the matching `Application` calls, are described in the [Help API](../help/index.md) chapter.

---

## Appearance

Client Tokens, client QSS and Themes registered on the config are in place before aIDE applies the persisted Theme for the first time, so it is applied once, complete, at startup:

```cpp
aide::ApplicationConfig config;
config.defineToken("dps-bar", QColor(lightDpsBar), QColor(darkDpsBar))
      .addStyleSheet("QProgressBar#dpsBar::chunk { background: ${dps-bar}; }")
      .registerTheme(myTheme());
```

`appearanceRegistrations()` returns everything registered, in order. Writing Themes, Client Tokens and client QSS is described in [Themes and Styling](../core/themes.md).

---

## Value semantics

`ApplicationConfig` is an ordinary copyable value with a private implementation (pImpl), so its binary layout stays stable as new toggles are added — extending it is an additive enum value plus a default-table entry, never a public layout change. Copies deep-copy their overrides, so a copy can be modified without affecting the original.
