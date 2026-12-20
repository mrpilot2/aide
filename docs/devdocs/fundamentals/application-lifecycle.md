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

## Shutdown

Cleanup happens automatically when `Application` goes out of scope. There is no explicit shutdown API.
