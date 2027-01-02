# Plugins

A **Plugin** is a separately built extension of your application: a native C++/Qt shared library that aIDE finds in an Install Location and loads into the application's process at run time. The user enables and disables it on the Plugins settings page. While it runs, it adds actions, menus, settings pages, Tool Windows, notifications, Themes, Close Checks, translations and Help Topics, and it uses the Services your application and other Plugins publish. When it stops, aIDE removes what it added.

A Plugin is trusted code: it runs in your process with your rights, and aIDE doesn't sandbox it (see [Limits](limits.md)).

---

## Two audiences

This chapter is written for two kinds of readers:

| You are | You… | Read |
|---------|------|------|
| **Client developer** | build an application on aIDE and decide whether it takes Plugins, which ones it requires, and what it offers them | [Enabling Plugins](enabling.md), [Services](services.md), [Plugin SDK](plugin-sdk.md), [Crash Recovery](crash-recovery.md) |
| **Plugin author** | build a Plugin for an application that ships a Plugin SDK | [Writing a Plugin](writing-a-plugin.md), [Plugin Context](plugin-context.md), [Dependencies](dependencies.md), [Translations and Help](translations-and-help.md), [Running and Debugging](running-and-debugging.md), [Testing](testing.md) |

Both read [Sample Plugins](sample-plugins.md) and [Limits](limits.md). The author pages are generic: they say "your application's Plugin SDK" and use the demo's `demo::WorkspaceService` as the example, so a client can link its Plugin authors to them and only document what is its own (see [What to document for your Plugin authors](plugin-sdk.md#what-to-document-for-your-plugin-authors)).

---

## Concepts

```mermaid
flowchart LR
    subgraph Client["Client application"]
        Config["ApplicationConfig<br/>Feature::Plugins"]
        SDK["Plugin SDK<br/>Service headers, application ID,<br/>Plugin API Version"]
        ClientServices["Client Services"]
    end

    subgraph aIDE
        Locations["Install Locations"]
        Check["Compatibility check"]
        Context["Plugin Context"]
        Page["Plugins settings page<br/>Enabled Choice"]
    end

    subgraph Plugin
        Descriptor["Plugin Descriptor<br/>plugin.json"]
        Code["PluginInterface<br/>start() / stop()"]
    end

    Config --> Locations
    Locations -->|finds| Descriptor
    SDK -->|built against| Plugin
    Descriptor --> Check
    Check -->|compatible and enabled| Code
    Page -->|enables, disables| Code
    Context -->|given to start()| Code
    ClientServices -->|published to| Context
```

| Term | Meaning |
|------|---------|
| **Install Location** | A folder your application names, in which aIDE looks for Plugins, one folder per Plugin |
| **Plugin Descriptor** | What a Plugin declares about itself (`plugin.json`: ID, name, version, vendor, dependencies, …), embedded in the library and read without running its code |
| **Plugin ID** | The Plugin's dot-separated identifier, such as `com.acme.charts`; never changed once published |
| **Plugin SDK** | What your application ships to Plugin authors: your Service headers, application ID and Plugin API Version, tied to your exact aIDE and Qt |
| **Plugin API Version** | The version of what your application offers to Plugins; a Plugin built for another one is incompatible |
| **Service** | A plain C++ interface that your application or a Plugin publishes for Plugins to look up |
| **Plugin Context** | What a Plugin is given in `start()`: its descriptor, logger and settings, and access to everything it may contribute to or use |
| **Enabled Choice** | The user's saved decision whether a Plugin should run |
| **Required Plugin** | A Plugin your application makes run whatever the Enabled Choice is |
| **Central Widget Plugin** | The one Required Plugin your application lets set the main window's central widget |
| **Plugin Dependency**, **Optional Dependency** | Another Plugin without which a Plugin doesn't run, or which it uses only when it runs |
| **Crash Suspect** | A Plugin whose code aIDE was running when the application last closed unexpectedly |
| **Start Without Plugins** | A session in which no Plugin is loaded |

The full definitions are in the [glossary](https://github.com/mrpilot2/aide/blob/main/GLOSSARY.md#plugins).

---

## Plugins need a shared aIDE

aIDE and its Plugins share C++ types, singletons and Qt's meta-object system, so each type must exist once in the process. That needs aIDE and Qt built as shared libraries (`BUILD_SHARED_LIBS=ON`, the `*-shared-*` presets). With a static aIDE:

- `ApplicationConfig::isAvailable(Feature::Plugins)` is `false`;
- enabling `Feature::Plugins` logs a warning naming the cause, and the application runs without Plugins;
- `aide_add_plugin()`, `aide_add_plugin_sdk()` and the other Plugin helpers stop CMake with an error.

The reasons are in [ADR 0005](https://github.com/mrpilot2/aide/blob/main/docs/adr/0005-plugin-system-requires-shared-aide.md).

---

## Plugin States

Every Plugin aIDE found, and every Required Plugin it didn't, has a Plugin State for the current session. It can differ from the Enabled Choice, for example until a restart:

| `PluginState` | Meaning | Its code ran? |
|---------------|---------|---------------|
| `Invalid` | Its descriptor is unusable, or it shares its folder or its Plugin ID with another Plugin in the same Install Location | No |
| `Incompatible` | Built for another application, Plugin API Version, aIDE, Qt or compiler settings, or refused by your [filter](enabling.md#which-plugins-run) | No |
| `NotRunning` | Not started yet, stopped, disabled, a missing Required Plugin, a required dependency doesn't run, skipped after a crash, or started without Plugins | Maybe earlier |
| `Running` | Started | Yes |
| `Failed` | Couldn't be loaded, started or stopped, or is in a dependency cycle | Yes, or its library didn't load |

"Restart required" isn't a state but a marker on a record: a changed Enabled Choice takes effect only after a restart. Read the states with [`app.plugins()`](enabling.md#reading-the-plugin-states).

---

## Where to start

- **Client developers:** turn the feature on and name your Install Locations in [Enabling Plugins](enabling.md), publish what Plugins may use in [Services](services.md), and build the package for your Plugin authors in [Plugin SDK](plugin-sdk.md).
- **Plugin authors:** start with [Writing a Plugin](writing-a-plugin.md), run your Plugin from its build folder with [Running and Debugging](running-and-debugging.md), and test it with the Plugin Test Host in [Testing](testing.md).
- **Both:** the demo's two sample Plugins, in [`demo/plugins/`](https://github.com/mrpilot2/aide/tree/main/demo/plugins), show a client SDK and every kind of contribution (see [Sample Plugins](sample-plugins.md) and the [Demo walkthrough](../demo/walkthrough.md#plugins)).
