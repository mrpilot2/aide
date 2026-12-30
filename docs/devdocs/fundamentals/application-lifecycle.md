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

With [`Feature::Plugins`](application-config.md#plugins) on, constructing `Application` finds the Plugins and reads their descriptors without running any of their code. Call `app.startPlugins()` before `exec()` to load and start them, in [dependency order](application-config.md#plugin-dependencies), with ties broken by Plugin ID.

- A Plugin that was built for another application, Plugin API Version, aIDE or Qt is never loaded; the user gets a notification (see [Compatibility](application-config.md#compatibility)).
- A Plugin that can't be loaded, returns a failure from `start()` or throws is logged as an error with the reason, and one notification lists all of them, together with the Plugins whose required dependencies are missing, invalid, incompatible, the wrong version or failed. The other Plugins and the application carry on.
- A Plugin whose dependency the user disabled doesn't start, and isn't in that notification.
- Plugins that are [disabled](application-config.md#which-plugins-run) don't start.
- If a Plugin crashed the application while aIDE ran its code in the last session, `startPlugins()` first asks the user what to do with it, before it loads any Plugin (see [Crash recovery](application-config.md#crash-recovery)). With [Start Without Plugins](application-config.md#start-without-plugins), it loads none.
- `startPlugins()` returns the Required Plugins that aren't running, including the required dependencies of Required Plugins. Decide there whether your application can go on without them.
- If the event loop runs and you haven't called `startPlugins()`, a warning is logged. This includes the event loop of a dialog you show before it.
- Plugins stop in the exact reverse of their start order, so dependents stop first, when the application quits (`QCoreApplication::aboutToQuit`), or when `Application` is destroyed if the event loop never ran.
- aIDE calls Plugins on the GUI thread, and logs how long each start and stop took.
- While the application runs, the user enables and disables Plugins on the [Plugins settings page](application-config.md#the-plugins-settings-page). A disabled Plugin stops (`stop()`, then its contributions are removed and its object destroyed) after its running dependents; an enabled one starts with a new object. Before that, aIDE asks every affected Plugin's `cannotStopReason()`; a Plugin that returns a reason, or one with `"requiresRestart": true`, keeps the whole change for the next start. Libraries stay loaded until the application exits.

### Services

A Service is a plain C++ interface that your application or a Plugin publishes, and that Plugins look up by type. It needs no `QObject` or macro, only its Service ID: an ID text and a whole-number version.

```cpp
#include <aide/serviceid.hpp>

class CadModelInterface
{
public:
    static constexpr aide::ServiceId serviceId{"com.acme.cad-model", 1};

    virtual ~CadModelInterface() = default;
    // ...
};
```

Publish your application's Services before `startPlugins()`; later ones are refused and logged as errors:

```cpp
#include <aide/servicepublisherinterface.hpp>

app.services().publish<CadModelInterface>(model); // false if refused
```

A Plugin finds them in `start()` and keeps the pointer until `stop()` returns:

```cpp
#include <aide/servicesinterface.hpp>

auto* model = context.services().find<CadModelInterface>();
if (model == nullptr) {
    return aide::PluginStartResult::failure(tr("The CAD model is missing"));
}
```

- Services are matched by the ID text, and the version must be the same; a mismatch finds nothing and logs both versions. Publish several versions side by side to keep older Plugins working. Every failed lookup is logged with the Service ID and the reason.
- Each Service ID and version has one provider: a second `publish()` returns `false` and logs an error. If many Plugins should contribute something, such as file importers, publish a registry Service that each of them registers with.
- The provider owns the object; aIDE only keeps a pointer. Your Service objects must live until the Plugins have stopped: until the application quit or `Application` was destroyed.
- The prefix `aide.` is reserved. A Plugin's Service IDs must start with its Plugin ID, and it publishes them during its own `start()` only. aIDE withdraws them after its `stop()` or a failed `start()`, before it destroys the Plugin object.
- Nobody withdraws a Service by hand, so there are no notifications about Services that come and go. What changes, such as the open model, belongs in the Service, for example `currentModel()` and a signal.
- Publish and find on the GUI thread only. A Service's own functions are GUI-thread only unless its documentation says otherwise.
- Put the headers of your Services into your Plugin SDK. A Service with signals or other compiled code goes into a shared library that your application links too, and that exports the class.

#### Registration

`aide::Registration` (`aide/registration.hpp`) is a move-only handle that undoes a registration when it is destroyed. Return it from the functions of a registry Service; the Plugin keeps it as a member, so nothing calls into a stopped Plugin:

```cpp
aide::Registration ImporterRegistry::addImporter(ImporterInterface& importer)
{
    m_importers.push_back(&importer);
    return aide::Registration{[this, &importer] { std::erase(m_importers, &importer); }};
}
```

`reset()` undoes it early; a default-constructed or moved-from Registration undoes nothing. The function it is given must not throw.

### The list of Plugins

`app.plugins()` is a read-only list of every Plugin found, and of the Required Plugins that are missing:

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

Each `aide::PluginRecord` has the descriptor, the Plugin State, whether the Plugin is enabled (the user's Enabled Choice, or your default if they made none), the reason why the Plugin doesn't run, whether it is required (`requiredBy` names the Required Plugins that need it, if the client doesn't require it itself) or needs a restart. The Plugin State is one of:

| `PluginState` | Meaning |
|---------------|---------|
| `Invalid` | Its descriptor is unusable, or it shares its folder or its Plugin ID with another Plugin in the same Install Location |
| `Incompatible` | Built for something else than this application, or refused by your filter |
| `NotRunning` | Not started yet, stopped, disabled, a missing Required Plugin, or a required dependency doesn't run |
| `Running` | Started |
| `Failed` | Couldn't be loaded, started or stopped, or is in a dependency cycle |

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
