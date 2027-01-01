# Writing a Plugin

For Plugin authors: how to write, build and install a Plugin for an application that ships a Plugin SDK. The examples use a `MyApplication` Plugin SDK and the demo's `demo::WorkspaceService`; your application's documentation names its own package, Services and Install Locations.

The other author pages build on this one: [Plugin Context](plugin-context.md), [Dependencies](dependencies.md), [Translations and Help](translations-and-help.md), [Running and Debugging](running-and-debugging.md) and [Testing](testing.md). The [Sample Plugins](sample-plugins.md) show all of it in working code.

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
cmake_minimum_required(VERSION 3.26)
project(myplugin LANGUAGES CXX VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Only the exact version of the release you target is compatible. The package
# finds aIDE and Qt and provides aide_add_plugin() and the other helpers.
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
#include <QCoreApplication> // Q_DECLARE_TR_FUNCTIONS
#include <aide/plugininterface.hpp>

namespace demo
{
    class WorkspaceService;
} // namespace demo

namespace acme
{
    class MyPlugin : public aide::PluginInterface
    {
        Q_DECLARE_TR_FUNCTIONS(acme::MyPlugin) // tr() without being a QObject

    public:
        aide::PluginStartResult start(aide::PluginContext& context) override;
        void stop() override;

    private:
        demo::WorkspaceService* m_workspace{nullptr};
    };
} // namespace acme
```

```cpp
// myplugin.cpp
#include "myplugin.hpp"

#include <aide/plugincontext.hpp>
#include <demo/workspaceservice.hpp>

aide::PluginStartResult acme::MyPlugin::start(aide::PluginContext& context)
{
    m_workspace = context.services().find<demo::WorkspaceService>();
    if (m_workspace == nullptr) {
        return aide::PluginStartResult::failure(tr("The workspace is missing"));
    }
    m_workspace->showMessage(tr("My Plugin is running"));
    return aide::PluginStartResult::success();
}

void acme::MyPlugin::stop()
{
    m_workspace = nullptr; // valid until stop() returns
}
```

`start()` returns `aide::PluginStartResult::success()`, or `failure(reason)` with a text for the user. The [Plugin Context](plugin-context.md) gives the Plugin access to the application and stays valid until `stop()` returns.

---

## Building with `aide_add_plugin()`

```cmake
aide_add_plugin(
  <target>
  SDK <Plugin SDK target>
  DESCRIPTOR <plugin.json>
  CLASS <C++ class>
  HEADER <header>
  SOURCES <source>...
  [TS_FILES <Plugin ID>_<language>.ts...]
  [OUTPUT_DIRECTORY <directory>]
)
```

| Argument | Meaning |
|----------|---------|
| `SDK` | The target of the application's Plugin SDK package, such as `MyApplication::PluginSdk`. It is linked, and the library records its application ID and Plugin API Version, so the Plugin runs only in that application |
| `DESCRIPTOR` | The [Plugin Descriptor](#plugin-descriptor); checked at configure time, and again whenever it changes |
| `CLASS` | The class that implements `aide::PluginInterface`, with its namespace. It needs a default constructor; the library's entry point is generated |
| `HEADER` | The header that defines `CLASS` |
| `SOURCES` | The Plugin's sources |
| `TS_FILES` | Its Qt Linguist files, see [Translations](translations-and-help.md#translations) |
| `OUTPUT_DIRECTORY` | Where the library is written, see below |

`<target>` is an ordinary shared library target: use `target_link_libraries()` and the like on it as usual. The library is named after the Plugin ID and written to `${CMAKE_BINARY_DIR}/plugins/<Plugin ID>/`, with no per-configuration subfolder and no debug postfix, so `${CMAKE_BINARY_DIR}/plugins` works as an Install Location during development (see [Running and Debugging](running-and-debugging.md)). `OUTPUT_DIRECTORY <directory>` writes it to `<directory>/<Plugin ID>/` instead, for example next to the application's executable, as the demo does with its Sample Plugins; a relative one is below `CMAKE_CURRENT_BINARY_DIR`.

`aide_add_plugin()` stops with an error if aIDE is static (Plugins need a shared aIDE), if the Qt it finds isn't exactly the one aIDE was built with, or if the descriptor or a `TS_FILES` name is wrong. If the compiler settings differ from aIDE's, the generated code doesn't compile, with a message that names the difference (see [Compatibility](#compatibility)).

---

## Plugin Descriptor

`plugin.json` is a JSON object whose values are texts, except `dependencies` and `requiresRestart`:

| Field | Required | Rule |
|-------|----------|------|
| `id` | yes | The Plugin ID: at least two segments of `a-z`, `0-9`, `_` and `-`, separated by dots, such as `com.acme.charts`. Never change it once the Plugin is published: the user's Enabled Choice, the Plugin's settings and its IDs hang on it. The prefix `aide.` is reserved |
| `name` | yes | In English; translatable. Shown on the Plugins settings page |
| `version` | yes | `major.minor.patch`, only numbers. If you leave it out, `aide_add_plugin()` uses your `PROJECT_VERSION` |
| `vendor` | yes | Who makes the Plugin |
| `description` | no | In English; translatable |
| `group` | no | The Plugin Group the settings page lists it under, in English; the application translates the names of its groups. Without one it is under **Other** |
| `projectUrl`, `docsUrl` | no | `http` or `https`; links on the settings page's detail pane |
| `helpBaseUrl` | no | `http` or `https` without `?` or `#`: the Plugin's help site, see [Help Topics](translations-and-help.md#help-topics) |
| `copyright`, `license` | no | Preferably an SPDX identifier, such as `MIT`, for `license` |
| `dependencies` | no | The Plugins it needs, see [Dependencies](dependencies.md) |
| `requiresRestart` | no | `true` if enabling or disabling the Plugin takes effect only after a restart, see [Lifecycle](#lifecycle) |

A URL must not have a user name, and characters such as spaces must be percent-encoded.

Translations are further fields with the language in brackets, such as `"name[de]"` or `"description[pt_BR]"`. `aide::PluginDescriptor` returns the text in the application's language, and the untranslated one if there is none.

`aide_add_plugin()` checks the file when CMake configures your project, and again whenever the file changes. Anything missing, malformed or unknown is an error. The application reads the descriptor from the library without running the Plugin, and is more lenient:

| Problem | What the application does |
|---------|---------------------------|
| A required field is missing or malformed | The Plugin is Invalid: none of its code runs, and the log has the reason |
| An optional field is malformed | Ignores the field and logs a warning |
| A field is unknown | Ignores the field and logs it at debug level |
| The descriptor was written in a newer format than this aIDE knows | The Plugin is Incompatible |

---

## Lifecycle

aIDE calls everything in `PluginInterface` on the GUI thread, one Plugin at a time. When the application starts and stops Plugins is in [When Plugins start and stop](enabling.md#when-plugins-start-and-stop).

1. **Constructor.** aIDE loads the library and default-constructs `CLASS`. Do nothing noteworthy here: aIDE is only available from `start()` on. Then aIDE installs the Plugin's [translations](translations-and-help.md#translations), so `tr()` in the constructor isn't translated yet.
2. **`start(context)`.** Find the Services you need, publish your own, and register your contributions through the [Plugin Context](plugin-context.md). Return `success()`, or `failure(reason)` if the Plugin can't run, for example because a Service is missing.
3. **Running.** Your actions, Tool Windows, settings pages and Close Checks are called as the user uses them. You may add and remove contributions until `stop()` returns.
4. **`stop()`.** Release what aIDE can't see: finish your own threads, stop timers, disconnect from Services, close your own windows, and forget the Services you found, which are valid until `stop()` returns. aIDE calls it when the user disables the Plugin, when one of its required dependencies stops, when an [Optional Dependency](dependencies.md#optional-dependencies) is switched on or off and the Plugin is restarted, and when the application quits.
5. **Destruction.** aIDE removes the Plugin's contributions and then withdraws the Services it published, destroys the Plugin object, and removes its translations last, so the destructor may still translate.

- **Failures.** An exception from the constructor or `start()`, or a `failure()`, makes the Plugin Failed with the reason: aIDE removes what it added and destroys the object **without** calling `stop()`. An exception from `stop()` is logged, the cleanup completes, and the Plugin is Failed with the exception's text. The Enabled Choice stays, so the Plugin is tried again at the next start, or when the user switches it off and on. Exceptions from your slots aren't caught.
- **A new object each time.** Disabling destroys the Plugin object; enabling it again creates a new one and calls `start()` on it. But the library stays loaded until the application exits, so statics keep their values and an updated library is used only after a restart (see [Limits](limits.md#libraries-are-never-unloaded)). Keep state in members.
- **Settings.** The user's choices and your settings survive a stop: keep what must persist in the Plugin Context's [settings](plugin-context.md#settings-and-logging).

### `requiresRestart`

Declare `"requiresRestart": true` if your Plugin can't be started or stopped while the application runs, for example because it patches something at startup that it can't undo. One flag covers both directions and is trusted as it is. When the user enables or disables such a Plugin, aIDE saves the choice and marks the Plugin "restart required" instead of starting or stopping it; a banner offers the restart. Its dependents are handled the same way: all or nothing (see [The Plugins settings page](enabling.md#the-plugins-settings-page)).

The Plugin still starts with the application and stops when it quits, and `start()` and `stop()` must still work then.

### Refusing to stop

If your Plugin is in the middle of something it can't interrupt, such as a long export, override `cannotStopReason()`:

```cpp
std::optional<QString> MyPlugin::cannotStopReason()
{
    if (m_export.isRunning()) {
        return tr("An export is running. Wait for it to finish, or restart.");
    }
    return std::nullopt;
}
```

aIDE asks it before the user's Enabled Choice stops the Plugin, and before it restarts the Plugin because an [Optional Dependency](dependencies.md#optional-dependencies) was switched on or off. A reason, or an exception, keeps the Plugin running until the next start of the application: aIDE saves the choice, marks the Plugin "restart required" and shows the reason. If any Plugin of the affected set refuses, none of them stops. It isn't asked when the application quits: `stop()` is called then anyway.

---

## Installing a Plugin

```cmake
aide_install_plugin(
  myplugin
  DESTINATION plugins
  LIBRARIES myplugin_engine
)
```

This installs the Plugin into `<DESTINATION>/<Plugin ID>/`, so `DESTINATION` is the Install Location (see [Install Locations](enabling.md#install-locations) for the folder rules); a relative one is below `CMAKE_INSTALL_PREFIX`. `LIBRARIES` are shared library targets of your project that the Plugin needs. They are installed next to it; import libraries aren't installed.

A Plugin finds the libraries in its own folder on every platform, and that folder isn't searched for anything else in the process:

| Platform | How |
|----------|-----|
| Linux, macOS | `aide_install_plugin()` sets the run path of the Plugin and its `LIBRARIES` to their own folder (`$ORIGIN`, `@loader_path`), and on macOS their install names to `@rpath/…` |
| Windows | aIDE searches the Plugin's folder while it loads the Plugin. In the build folder, put the DLLs next to the Plugin yourself, for example with `RUNTIME_OUTPUT_DIRECTORY` |

- Install prebuilt libraries into the same folder with `install(FILES)`. `aide_install_plugin()` doesn't collect what else the Plugin needs.
- Never bring Qt, aIDE, spdlog or fmt: Plugins use the application's copies. `aide_install_plugin()` refuses them as `LIBRARIES`, and the application logs a warning if it finds one in a Plugin's folder.
- If the application or another Plugin has already loaded a library of the same name, yours may not be used, whatever its version. Link libraries statically, with hidden symbols, where you can (see [Limits](limits.md#library-version-conflicts)).

A Plugin that the system can't load, because a library is missing or macOS refuses its signature, has Failed, and its reason is the system's text. Windows doesn't name the missing library; [Running and Debugging](running-and-debugging.md#finding-missing-libraries) shows how to find it.

---

## Compatibility

Your Plugin runs only in the application and with the aIDE, Qt, spdlog, fmt and compiler settings it was built for. `aide_add_plugin()` records them for you from the Plugin SDK and stops the build if your setup differs; the application lists a mismatching Plugin as Incompatible and never runs its code. So:

- Build against the Plugin SDK of the exact release you target, with the compiler and standard library it names.
- On Windows, build in the configuration of the application: Release or RelWithDebInfo for a Release application (see [RelWithDebInfo on Windows](running-and-debugging.md#relwithdebinfo-on-windows)).
- Rebuild for every release of the application, or every change of its Plugin API Version, as its documentation says.

The checked values are in [Compatibility](plugin-sdk.md#compatibility), and what can't be checked in [Limits](limits.md).
