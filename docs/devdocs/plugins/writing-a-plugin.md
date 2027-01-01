# Writing a Plugin

For Plugin authors: how to write, build, install and test a Plugin for an application that ships a Plugin SDK. The examples use a `MyApplication` Plugin SDK; your application's documentation names its own package, Services and Install Locations.

---

## A minimal Plugin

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

### Translations

A Plugin ships its own translations in its library. Pass its Qt Linguist files as `TS_FILES`, each named after the Plugin ID and a language, else the configuration stops with an error:

```cmake
aide_add_plugin(
  myplugin
  # ... as above
  TS_FILES translations/com.acme.myplugin_de.ts translations/com.acme.myplugin_fr.ts
)
```

They are compiled under `:/aide/plugins/<Plugin ID>/translations/` through `qt_add_translations()`, which needs Qt's LinguistTools and creates its usual lupdate target to update the files from your sources. aIDE installs the translations for the application's language after loading the library, before `start()`, and removes them once the Plugin object is destroyed after `stop()` or a failed `start()`. The language follows aIDE's: if the Plugin lacks it, its texts stay English, without a message. The Plugin's languages aren't offered as languages of the application.

## Plugin Context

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
| `closeChecks()` | Registering [Close Checks](../fundamentals/application-lifecycle.md#close-checks), which run before the application's own |
| `services()` | Finding the [Services](services.md) of your application and of other Plugins, and publishing its own during `start()` |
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

## Installing a Plugin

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

## Testing a Plugin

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

## Plugin Descriptor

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
| `requiresRestart` | no | `true` if enabling or disabling the Plugin takes effect only after a restart, see [The Plugins settings page](enabling.md#the-plugins-settings-page) |

A URL must not have a user name, and characters such as spaces must be percent-encoded.

Translations are further fields with the language in brackets, such as `"name[de]"` or `"description[pt_BR]"`. `aide::PluginDescriptor` returns the text in the application's language, and the untranslated one if there is none.

`aide_add_plugin()` checks the file when CMake configures your project, and again whenever the file changes. Anything missing, malformed or unknown is an error. The application reads the descriptor from the library without running the Plugin, and is more lenient:

| Problem | What the application does |
|---------|---------------------------|
| A required field is missing or malformed | The Plugin is invalid: none of its code runs, and the log has the reason |
| An optional field is malformed | Ignores the field and logs a warning |
| A field is unknown | Ignores the field and logs it at debug level |
| The descriptor was written in a newer format than this aIDE knows | The Plugin is incompatible |

### Plugin Dependencies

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
- The required dependencies of a [Required Plugin](enabling.md#which-plugins-run) are required too, transitively, and record which Required Plugins need them in `PluginRecord::requiredBy`. Optional ones aren't.

Each Plugin needs a folder of its own directly inside an Install Location; the folder's name doesn't matter. Other libraries in that folder are left alone, but two Plugins in one folder are both invalid, which usually means that an update left an old library behind. Libraries that lie directly in the Install Location are ignored with a warning in the log.

## Compatibility

Your Plugin runs only in the application and with the aIDE, Qt, spdlog, fmt and compiler settings it was built for. `aide_add_plugin()` records them for you from the Plugin SDK and stops the build if your setup differs; the application lists a mismatching Plugin as Incompatible and never runs its code. See [Compatibility](plugin-sdk.md#compatibility) and [Limits](limits.md).
