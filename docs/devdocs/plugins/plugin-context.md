# Plugin Context

For Plugin authors: what a Plugin can add to and use in the application. `start()` receives an `aide::PluginContext` (`aide/plugincontext.hpp`), through which the Plugin does everything that concerns the application. Reaching the `Application` through `qApp` instead is not supported.

The context is valid from the call of `start()` until `stop()` returns, and usable on the GUI thread only; just the loggers work on every thread.

---

## An example

```cpp
aide::PluginStartResult MyPlugin::start(aide::PluginContext& context)
{
    // m_open is a QAction member of the Plugin.
    const auto open  = context.makeId("open-model");
    const auto tools = context.makeId("tools");
    context.actions().registerAction(&m_open, open, "Opens a model",
                                     {QKeySequence(Qt::CTRL | Qt::Key_M)});
    using aide::constants::CONSTANTS;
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

---

## What the context offers

| Function | Gives the Plugin |
|----------|------------------|
| `descriptor()` | Its own Plugin Descriptor |
| `makeId(level)` | IDs that start with its Plugin ID, such as `com.acme.myplugin.open-model`; add further levels to the result as needed. `level` isn't copied, so pass a string literal |
| `actions()` | Registering its actions, see [Action Registry](../core/action-registry.md). The Plugin keeps owning them |
| `menus()` | Adding actions, separators and its own submenus to any menu, see [Extending an existing menu](../core/action-registry.md#extending-an-existing-menu). The application's documentation names the menus it offers |
| `toolWindows()` | Registering, showing and hiding its [Tool Windows](../ui/tool-windows.md); those of others can only be queried |
| `settingsPages()` | Adding [settings pages](../core/settings/adding-settings-pages.md) and removing its own. The Plugins page is applied last, so a Plugin's page is saved before it disappears |
| `notifications()` | Registering its [Notification Groups](../core/notifications.md), and posting to and removing notifications of those groups |
| `banners()` | Showing Banners above the central widget, and closing its own |
| `appearance()` | Adding [Themes, Client Tokens and style sheets](../core/themes.md), and reading the active appearance |
| `closeChecks()` | Registering [Close Checks](../fundamentals/application-lifecycle.md#close-checks) |
| `services()` | Finding the [Services](services.md) of the application and of the Plugins it [depends on](dependencies.md), and publishing its own during `start()` |
| `declareHelpTopic(id)` | Declaring its [Help Topics](translations-and-help.md#help-topics) `<Plugin ID>/<rest>` |
| `setCentralWidget(widget)` | Setting the main window's central widget, if the application named it the Central Widget Plugin, see [below](#the-central-widget) |
| `logger()`, `logger(name)` | The logger `<Plugin ID>`, and loggers `<Plugin ID>.<name>` for its parts |
| `versionableSettings()`, `unversionableSettings()` | Its own part of [both stores](../core/settings/settings-interface.md#the-two-settings-stores) |
| `dialogParent()` | The parent for its dialogs |

`actions()`, `menus()`, `toolWindows()`, `notifications()`, `banners()` and `appearance()` return the interfaces `ActionContributionsInterface`, `MenuContributionsInterface`, `ToolWindowContributionsInterface`, `NotificationContributionsInterface`, `BannerContributionsInterface` and `AppearanceContributionsInterface`. The application's `ActionRegistryInterface`, `ToolWindowManagerInterface`, `NotificationManagerInterface`, `MainWindowInterface` and `AppearanceManager` extend them, so a helper function that takes one of them works in an application and in Plugins. `settingsPages()` returns a `SettingsPageContributionsInterface`, whose `addPage()` returns `false` where `SettingsPageRegistry::addPage()` throws.

---

## Rules for contributions

- **IDs.** The first level of the IDs of actions, submenus, Tool Windows and Notification Groups must be the Plugin ID: use `makeId()`. The ID text of a Service the Plugin publishes must start with the Plugin ID too. Others are refused and logged as errors. So is changing or removing what others added.
- **First come, first served.** Settings page groups and Theme names needn't start with the Plugin ID, but the first registration keeps a settings page group, a Theme name or a token name: the Plugin's call then returns `false` and logs an error naming the Plugin, which keeps running.
- **Notifications.** A Plugin posts only to the Notification Groups it registered.
- **Appearance.** What a Plugin adds to the appearance in `start()` is applied once, when `start()` returns; a Theme of the Plugin that is the user's saved choice becomes active then. Until then, `color()`, `metric()` and `colorScheme()` return the values from before `start()`, so a token defined in `start()` can't be read there yet.
- **Close Checks.** A Plugin's Close Checks run before the application's, those of a Plugin that started later first, and those of one Plugin in registration order. One that throws is logged as an error naming the Plugin and counts as `CloseCheckAnswer::GoOn`.
- **When and where.** The Plugin can add and remove things from `start()` until `stop()` returns, on the GUI thread only. Additions at any other time or on another thread are refused and logged as errors. Loggers work on every thread, also after `stop()`.
- **Left to the application.** The context leaves out what only the application and the user decide: switching the active Theme or font, changing shortcuts of existing actions, Do Not Disturb, clearing the notification log, and applying or editing Tool Window Layouts. The central widget is the application's too, unless it names the Plugin that sets it.

---

## The central widget

An application built from Plugins, as Qt Creator is, lets one of them make the main window's content. It names that Plugin, the Central Widget Plugin, which also makes it a [Required Plugin](enabling.md#which-plugins-run):

```cpp
config.setCentralWidgetPlugin(aide::PluginId{"com.example.workbench"});
```

The Plugin sets the widget in `start()`, or later while it runs:

```cpp
aide::PluginStartResult WorkbenchPlugin::start(aide::PluginContext& context)
{
    auto* editors = new EditorArea;
    if (!context.setCentralWidget(editors)) {
        delete editors; // not the Central Widget Plugin
        return aide::PluginStartResult::failure(tr("Can't show the editors"));
    }
    return aide::PluginStartResult::success();
}
```

- The widget goes below the Banners, into the central area of the Tool Windows layout if there is one. aIDE takes ownership of it; if `setCentralWidget()` returns `false`, the Plugin keeps it.
- Every other Plugin is refused, with an error in the log.
- The application's own central widget is kept hidden meanwhile. A later call deletes the Plugin's previous widget right away; `setCentralWidget(nullptr)` deletes it and shows the application's again.
- A Required Plugin still stops: when `start()` fails, when the user skips it after a crash or starts without Plugins, and when the application quits. aIDE then deletes the Plugin's widget, before the Plugin object, and shows the application's central widget again, or none.
- If the application sets a central widget while the Plugin runs, that one replaces the Plugin's and stays after it stopped.

---

## What aIDE removes

After `stop()` or a failed `start()`, and before it destroys the Plugin object, aIDE removes what the Plugin added through the context. The Plugin still owns its `QAction`s. The user's choices are kept, for the next time the Plugin runs.

| Contribution | On removal |
|--------------|------------|
| Actions | Removed from the registry, menus and toolbars; shortcuts the user changed are kept |
| Menu entries | Removed |
| Tool Windows | Closed, content, title actions and options menu entries destroyed; place kept |
| Settings pages | Removed, also from an open Settings dialog |
| Notification Groups | Removed from the Notifications page; the user's choices are kept. Their notifications stay in the log without their buttons; their balloons are closed |
| Banners | Closed |
| Central widget | Deleted; the application's is shown again |
| Themes, Client Tokens, style sheets | Removed, and the appearance applied once. An active Theme of the Plugin falls back to System; the user's saved choice applies again when the Plugin runs again |
| Close Checks | Removed |
| Declared Help Topics | Removed; the Plugin's topics no longer open on its help site |
| Services | Withdrawn, after everything else |

The Plugin cleans up what aIDE can't see, in `stop()`: its threads, timers, connections and own windows, and what it added to [Services](services.md#registry-services-and-registration). Keep an `aide::Registration` for each of those as a member, so the destructor undoes them at the latest.

---

## Settings and logging

- **Settings.** `versionableSettings()` is the Plugin's part of the store for the user's preferences, `unversionableSettings()` the one for what is only of use on this computer, such as a window geometry. Every key is below `Plugins/<Plugin ID>`, which isn't part of the keys the Plugin uses. The values stay stored when the Plugin stops, and when it is disabled.
- **Logging.** `logger()` is named after the Plugin ID, and `logger("import")` is `<Plugin ID>.import`, the same one for the same name. Both write to the application's log file (see [Logging](../core/logging.md)) and can be used on every thread, also after `stop()`.
