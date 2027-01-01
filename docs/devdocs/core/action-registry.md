# Action Registry

The action registry is the central catalogue of all `QAction`s in your application. It maps each action to a `HierarchicalId`, stores its default and user-overridden key sequences, and organises menus hierarchically.

**Header:** `aide/actionregistryinterface.hpp`  
**Access:** `app.actionRegistry()` → `shared_ptr<ActionRegistryInterface>`

---

## Registering actions

There are four `registerAction()` overloads, giving you control over description and default key sequences:

```cpp
auto actionRegistry = app.actionRegistry();
auto* myAction =
    new QAction(QObject::tr("New Project..."), app.mainWindow().get());

// Minimal — no description, no default shortcut
actionRegistry->registerAction(
    myAction,
    aide::HierarchicalId("Main Menu")("File")("New Project"));

// With description (shown in the keymap settings page)
actionRegistry->registerAction(
    myAction,
    aide::HierarchicalId("Main Menu")("File")("New Project"),
    "Create a new project");

// With default key sequence
actionRegistry->registerAction(
    myAction,
    aide::HierarchicalId("Main Menu")("File")("New Project"),
    {QKeySequence(Qt::CTRL | Qt::Key_N)});

// With both description and default key sequences
actionRegistry->registerAction(
    myAction,
    aide::HierarchicalId("Main Menu")("File")("New Project"),
    "Create a new project",
    {QKeySequence(Qt::CTRL | Qt::Key_N)});
```

!!! note
    The registry does not take ownership: it tracks the action through a `QPointer`. Give the action a parent, such as the menu or main window it belongs to. These four calls are alternatives; registering the same ID twice is ignored with a warning.

### Unregistering actions

`unregisterAction(id)` removes an action from the registry (and so from the Keymap) and from every menu and toolbar it was added to, for example when a plugin is turned off. It doesn't delete the `QAction`, and other widgets you added it to keep it. A shortcut the user assigned stays stored, so registering the same ID again restores it. Registering an ID that is still registered is ignored with a warning, so unregister first.

---

## Looking up actions

`action()` returns a `std::optional<QAction*>`, empty (with a logged warning) for an unknown ID:

```cpp
#include <aide/aideconstants.hpp>
using aide::constants::CONSTANTS;

auto opt = actionRegistry->action(CONSTANTS().FILE_SETTINGS);
if (opt.has_value()) {
    opt.value()->setEnabled(false);
}
```

`actions()` returns a reference to the full `std::map<HierarchicalId, Action>`:

```cpp
for (const auto& [id, entry] : actionRegistry->actions()) {
    // entry.action       — QPointer<QAction>
    // entry.description  — std::string
    // entry.defaultKeySequences
    // entry.keySequences (user-overridden)
    // entry.getActiveKeySequences() — returns user sequences if set, else defaults
}
```

---

## Creating and extending menus

### Creating a menu

`createMenu()` creates a new `QMenu` wrapped in a `MenuContainerInterface` and registers it under the given `HierarchicalId`:

```cpp
aide::MenuContainerInterface* toolsMenu =
    actionRegistry->createMenu(aide::HierarchicalId("Main Menu")("Tools"));

toolsMenu->menu()->setTitle(QObject::tr("&Tools"));
app.mainWindow()->menuBar()->addMenu(toolsMenu->menu());
```

Fill the menu as described below. An optional `QWidget* parent` overload lets you set the menu's parent widget. If the ID already has a menu, `createMenu()` returns that one.

### Extending an existing menu

Add a registered action, a separator or a submenu of your own to any menu by its ID, optionally before a given action. Each call returns a `MenuEntryHandle` that removes exactly that addition again:

```cpp
const aide::HierarchicalId fileMenu = CONSTANTS().MENU_FILE;
const auto exportMenu = aide::HierarchicalId("My App")("Export");

// myNewAction and myPdfAction were registered under these IDs before.
const auto action = actionRegistry->addActionToMenu(
    fileMenu, aide::HierarchicalId("Main Menu")("File")("New Project"),
    CONSTANTS().FILE_SETTINGS); // before Settings
const auto separator =
    actionRegistry->addSeparatorToMenu(fileMenu, CONSTANTS().FILE_SETTINGS);
const auto submenu = actionRegistry->addSubmenu(
    fileMenu, exportMenu, QObject::tr("Export")); // at the end
actionRegistry->addActionToMenu(
    exportMenu, aide::HierarchicalId("My App")("Export")("PDF"));

actionRegistry->removeFromMenu(separator);
actionRegistry->removeFromMenu(submenu);
```

- If the action to insert before is not in the menu, the entry goes to the end and a warning is logged.
- An unknown menu, an unregistered action, an action that is already in the menu and a submenu ID that is already taken are refused: the call logs a warning and returns a default-constructed handle.
- Removing an action from a menu keeps it registered and in other menus. Removing a submenu also removes everything added to it through these functions, but keeps the actions registered.
- Removing something that is already gone does nothing.
- A [Plugin](../plugins/index.md) adds to menus through `PluginContext::menus()`, which never hands out your `QMenu`. aIDE removes its entries and actions when it stops (see [Plugin Context](../plugins/writing-a-plugin.md#plugin-context)).
- Don't add to **Window > Tool Windows** or to the menus of saved Tool Window Layouts: aIDE empties and refills them, which drops what you added.

### Accessing the `QMenu`

For anything else, `getMenuContainer()` returns a `std::optional<MenuContainerInterface*>` for a menu that aIDE (or your own code) already created:

```cpp
auto fileMenuOpt = actionRegistry->getMenuContainer(
    aide::HierarchicalId("Main Menu")("File"));

if (fileMenuOpt.has_value()) {
    QMenu* fileMenu = fileMenuOpt.value()->menu();
    QObject::connect(fileMenu, &QMenu::aboutToShow, fileMenu,
                     [] { /* update your actions */ });
}
```

---

## Pre-registered menus and actions

aIDE pre-registers the following menus and actions. Use `CONSTANTS()` from `aide/aideconstants.hpp` to reference them:

| ID | Type | Description |
|---|---|---|
| `CONSTANTS().MENU_FILE` | Menu | `File` top-level menu |
| `CONSTANTS().MENU_VIEW` | Menu | `View` top-level menu; not created when `Feature::ViewFullscreenAction` is disabled |
| `CONSTANTS().MENU_WINDOW` | Menu | `Window` top-level menu; only with [Tool Windows](../ui/tool-windows.md#the-window-menu) on |
| `CONSTANTS().MENU_HELP` | Menu | `Help` top-level menu |
| `CONSTANTS().FILE_SETTINGS` | Action | Opens the settings dialog |
| `CONSTANTS().FILE_QUIT` | Action | Quits the application |
| `CONSTANTS().VIEW_FULLSCREEN` | Action | Toggles full screen (F11) |
| `CONSTANTS().HELP_CONTENTS`, `HELP_CONTEXT_HELP` | Actions | Open your web help; only while [help is active](../help/index.md#turning-help-on) |
| `CONSTANTS().HELP_SHOW_LOG_IN_FILE_MANAGER`, `HELP_REPORT_BUG` | Actions | Off by default; see [ApplicationConfig](../fundamentals/application-config.md#available-features) |
| `CONSTANTS().HELP_ABOUT_AIDE` | Action | Opens the About aIDE dialog |
| `CONSTANTS().HELP_ABOUT_QT` | Action | Opens the About Qt dialog |

---

## Modifying shortcuts programmatically

User-customised shortcuts are stored in `QSettings` and reloaded automatically. You can also modify them programmatically:

```cpp
actionRegistry->modifyShortcutsForAction(
    aide::HierarchicalId("Main Menu")("File")("New Project"),
    {QKeySequence(Qt::CTRL | Qt::Key_N), QKeySequence(Qt::CTRL | Qt::Key_T)});
```

This persists the shortcut to the user's settings, overriding the default. To restore the default, pass the action's `defaultKeySequences` (from `actions()`); the stored override is then removed. The ID must be registered, otherwise the call throws `std::out_of_range`.
