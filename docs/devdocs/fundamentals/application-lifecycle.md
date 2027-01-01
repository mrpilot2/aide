# Application Lifecycle

`aide::Application` is the single entry point for every aIDE-based program. It derives from `QApplication` and is usable in the same way — the key difference is that constructing it also wires the entire platform infrastructure.

**Header:** `aide/application.hpp`

---

## Pre-construction requirements

Set the Qt application identity before constructing `aide::Application`, because aIDE opens its `QSettings` and its log file during construction and Qt derives both locations from these values:

```cpp
aide::Application::setOrganizationName("MyCompany");  // required
aide::Application::setApplicationName("MyApp");        // recommended; defaults to the executable name
aide::Application::setApplicationDisplayName("My Application"); // optional, for title bars
```

!!! warning
    Constructing `aide::Application` without an organization name throws `std::runtime_error`.

---

## Construction

```cpp
const aide::Application app(argc, argv);
```

To opt into or out of built-in features, pass an [`ApplicationConfig`](application-config.md):

```cpp
aide::ApplicationConfig config;
config.setEnabled(aide::ApplicationConfig::Feature::ReportBugAction, true);

const aide::Application app(argc, argv, config);
```

During construction, `Application` internally creates and wires:

- **Logger** — spdlog-backed; the log file is written to the platform's cache location (see [Logging](../core/logging.md#log-file-location))
- **Settings stores** — two `SettingsInterface` instances (versionable and unversionable) backed by `QSettings`
- **Main window** — a `QMainWindow` with pre-built `File`, `View` and `Help` menus, and a `Window` menu with Tool Windows on
- **Action registry** — populated with the [built-in actions](../getting-started/overview.md#pre-built-menus-and-actions)
- **Appearance manager** — applies the persisted Theme; see [Appearance](../core/appearance.md)
- **Settings dialog** — including the built-in Appearance, Keymap and [Notifications](../core/notifications.md) settings pages
- **Notification manager** and balloon host — see [Notifications](../core/notifications.md)
- **Tool Window Manager** — refuses registrations unless Tool Windows are on; see [Tool Windows](../ui/tool-windows.md)

---

## Accessing platform services

All platform services are accessible via the `Application` instance:

```cpp
auto mainWindow    = app.mainWindow();       // shared_ptr<core::MainWindowInterface>
auto actionReg     = app.actionRegistry();   // shared_ptr<ActionRegistryInterface>
auto settings      = app.settingsProvider(); // shared_ptr<AideSettingsProvider>
auto translator    = app.translator();       // shared_ptr<TranslatorInterface>
auto& settingsPages = app.settingsPageRegistry(); // core::SettingsPageRegistry&
auto& notifManager  = app.notificationManager();  // NotificationManagerInterface&
auto& appearance    = app.appearanceManager();    // AppearanceManager&
auto& toolWindows   = app.toolWindowManager();    // ToolWindowManagerInterface&
auto& closeChecks   = app.closeCheckRegistry();   // CloseCheckRegistryInterface&
auto& services      = app.services();             // ServicePublisherInterface&
const auto& plugins = app.plugins();              // const PluginListInterface&
const auto& config  = app.config();               // const ApplicationConfig&
```

`application.hpp` only forward-declares most of these types; include the matching header (e.g. `aide/mainwindowinterface.hpp`) to use them.

`Application` also opens help (`showHelp()`, `showHelpContents()`, see the [Help API](../help/index.md#opening-help-from-code)) and enables the built-in Tool Windows (`enableNotificationsToolWindow()`, `enableLogToolWindow()`).

The logger is accessed statically (because it is also used before the app object exists):

```cpp
auto logger = aide::Application::logger();              // default logger
auto named  = aide::Application::logger("my_module");   // named logger
```

---

## Disabling console logging

Log output always goes to a log file. Debug builds of aIDE also log to the console; builds with `NDEBUG` defined don't. To suppress console output in debug builds too:

```cpp
aide::Application::disableLoggingToConsole();
```

Call this before construction so it takes effect from the first log message.

---

## Event loop

```cpp
return aide::Application::exec();
```

This is the standard `QApplication::exec()` — it blocks until the application quits.

---

## Plugins

With [`Feature::Plugins`](../plugins/enabling.md) on, the lifecycle has two more steps:

1. Constructing `Application` finds the Plugins and reads their descriptors, without running any of their code.
2. After construction, publish your [Services](../plugins/services.md) with `app.services()`, then call `app.startPlugins()` once, before `exec()`. It returns the Required Plugins that aren't running.

Plugins stop when the application quits, after the Close Checks, or when `Application` is destroyed if the event loop never ran. `app.plugins()` lists them with their Plugin States. See [When Plugins start and stop](../plugins/enabling.md#when-plugins-start-and-stop).

---

## Close Checks

A Close Check is a question aIDE asks before the application closes, for example because of unsaved work. It answers `GoOn` or `StayOpen` and may show its own modal dialog first:

```cpp
#include <aide/closecheckregistryinterface.hpp>

const auto handle = app.closeCheckRegistry().registerCloseCheck([&] {
    if (!document.isModified()) { return aide::CloseCheckAnswer::GoOn; }

    const auto reply = QMessageBox::question(
        mainWindow.get(), QObject::tr("Unsaved changes"),
        QObject::tr("Save your changes before closing?"),
        QMessageBox::Save | QMessageBox::Ignore | QMessageBox::Cancel);

    if (reply == QMessageBox::Ignore) { return aide::CloseCheckAnswer::GoOn; }
    return reply == QMessageBox::Save && document.save()
               ? aide::CloseCheckAnswer::GoOn
               : aide::CloseCheckAnswer::StayOpen;
});
```

- **When they run:** when the user closes the main window and when they choose **File → Quit** (`CONSTANTS().FILE_QUIT`), also while the main window is hidden. To quit from your own code with the same checks, trigger that action; `QApplication::quit()` skips them while the main window is hidden, and `QApplication::exit()` always does.
- **Order:** first those of the Plugins (through `PluginContext::closeChecks()`), those of a Plugin that started later first; then the application's; each in the order they were registered, and all before aIDE's own exit confirmation. The first `StayOpen` keeps the application open; later Close Checks and the exit confirmation don't run.
- **Don't discard data:** a Close Check may save, but must not throw data away, because a later one or the exit confirmation can still keep the application open.
- **Exceptions:** a Close Check that throws is logged as an error and counts as `GoOn`, so a broken one can't keep the user from closing the application.

Call `unregisterCloseCheck(handle)` before anything the Close Check uses is destroyed. It returns `false` and logs a warning if the handle is not registered. A Plugin's Close Checks are removed when it stops; a Plugin can unregister only its own.

---

## Shutdown

Cleanup happens automatically when `Application` goes out of scope. There is no explicit shutdown API.

---

## Command-line tools: aide::CoreApplication

For a tool without a GUI, construct `aide::CoreApplication` instead. It derives from `QCoreApplication`, so it needs no display, and it wires only aIDE's logger: no settings, no Plugins, no main window, no `ApplicationConfig`.

**Header:** `aide/coreapplication.hpp`  
**CMake target:** `Aide::AideCoreApplication`, which links Qt Core and aIDE's logger, but neither Qt Gui nor Qt Widgets.

```cpp
#include <aide/coreapplication.hpp>

int main(int argc, char* argv[])
{
    aide::CoreApplication::setOrganizationName("MyCompany");
    aide::CoreApplication::setApplicationName("mytool");

    const aide::CoreApplication app(argc, argv);

    if (app.arguments().contains("--verbose")) {
        aide::CoreApplication::enableLoggingToConsole();
    }

    auto log = aide::CoreApplication::logger();
    log->info("mytool started");
    // ...
    return 0;
}
```

- **Identity:** set both the organization and the application name before constructing it; without either, the constructor throws `std::runtime_error`. This is stricter than `aide::Application`, whose application name falls back to the executable's name: a tool's log file name should not depend on how its executable was renamed. The log file is the same as `aide::Application`'s, `<AppName>.log` in the [cache directory](../core/logging.md#log-file-location).
- **Logger:** `logger()` and `logger(name)` work as `aide::Application`'s do; both classes create their loggers through `aide::core::LoggerFactory`.
- **Console logging is off by default**, so that log lines don't mix into what the tool writes to stdout. `enableLoggingToConsole()` turns it on for the loggers created after the call, so call it after constructing the `CoreApplication` and before the first `logger()` call. As with `aide::Application`, builds with `NDEBUG` defined never log to the console.
