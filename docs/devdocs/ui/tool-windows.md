# Tool Windows

Tool Windows are the dockable panels around your central widget, in the style of JetBrains IDEs: a project tree on the left, a log at the bottom, and so on. You register them with the **Tool Window Manager**; aIDE places them, gives each a title bar and an activate action with an optional shortcut, and keeps at most one visible per place.

Tool Windows are rendered with Qt-Advanced-Docking-System (ADS), but no ADS type appears in aIDE's public headers ([ADR 0003](https://github.com/mrpilot2/aide/blob/main/docs/adr/0003-ads-optional-and-linked-dynamically.md)). ADS is LGPL-2.1, so Tool Windows are an optional build component and ADS is linked dynamically; see [Installation](../getting-started/installation.md#tool-windows-component) for `AIDE_ENABLE_TOOL_WINDOWS` and `AIDE_ALLOW_STATIC_ADS`.

---

## Turning Tool Windows on

Tool Windows need the build component **and** the runtime feature, which is off by default:

```cpp
aide::ApplicationConfig config;
if (aide::ApplicationConfig::isAvailable(
        aide::ApplicationConfig::Feature::ToolWindows)) {
    config.setEnabled(aide::ApplicationConfig::Feature::ToolWindows, true);
}
const aide::Application app(argc, argv, config);
```

With the feature off, `app.toolWindowManager()` still exists, but it refuses every registration (it returns `false` and logs a warning), so code that registers Tool Windows needs no extra checks.

---

## Anchors and Splits

Every Tool Window lives at one of six places: an **Anchor** (`ToolWindowAnchor::Left`, `Right` or `Bottom`) combined with a **Split** (`ToolWindowSplit::Primary` or `Secondary`). `aide::ToolWindowPlace` holds both as one value.

| Anchor | Primary | Secondary |
|---|---|---|
| Left | top half | bottom half |
| Right | top half | bottom half |
| Bottom | left half | right half |

Only one Tool Window per place is visible. Showing another Tool Window at the same place hides the current one (which emits `toolWindowHidden` for it). Tool Windows can never be docked into the central area ([ADR 0002](https://github.com/mrpilot2/aide/blob/main/docs/adr/0002-tool-windows-use-jetbrains-anchor-model-on-ads.md)).

---

## Registering a Tool Window

Describe the Tool Window with a `ToolWindowDescriptor` (`<aide/toolwindowdescriptor.hpp>`) and register it with the manager (`<aide/toolwindowmanagerinterface.hpp>`):

```cpp
#include <aide/toolwindowdescriptor.hpp>
#include <aide/toolwindowmanagerinterface.hpp>

app.toolWindowManager().registerToolWindow(
    aide::ToolWindowDescriptor{aide::HierarchicalId("Project"),
                               QObject::tr("Project")}
        .setIcon(QIcon::fromTheme("folder"))
        .setDefaultPlace(aide::ToolWindowAnchor::Left,
                         aide::ToolWindowSplit::Primary)
        .setInitiallyVisible(true)
        .setInitialSize(260)
        .setDefaultShortcut(QKeySequence(Qt::ALT | Qt::Key_1))
        .setHelpTopic(aide::HelpTopicId{"project-view"}),
    [] { return new ProjectTree; });
```

Only the **Tool Window ID** and the title are required:

| Option | Default | Meaning |
|---|---|---|
| ID (constructor) | — | A `HierarchicalId`, stable across releases: it names the activate action in the Keymap and the remembered placement. |
| title (constructor) | — | The translated title shown in the title bar and as the activate action's name. |
| `setIcon()` | none | Icon of the activate action and of the Tool Window Bar button. Without one, the button shows the title's first letter. The title bar doesn't show the icon. |
| `setDefaultPlace()` | Left, Primary | Anchor and Split the first time the ID is registered. |
| `setInitiallyVisible()` | `false` | Whether the Tool Window is shown when it is registered. |
| `setInitialSize()` | none | Pixels across the Anchor: the width at Left and Right, the height at Bottom. |
| `setDefaultShortcut()` | none | Default shortcut of the activate action; users can change it in the Keymap. |
| `setHelpTopic()` | none | The Tool Window's Help Topic. |

`registerToolWindow()` returns `false`, registering nothing, when Tool Windows are off, the ID is already registered, or the factory or widget is null.

### Factories and finished widgets

The factory overload takes a `ToolWindowFactory` (`std::function<QWidget*()>`). aIDE calls it **once, the first time the Tool Window is shown**, so a Tool Window that is never opened costs nothing at startup. If the Tool Window is initially visible, the factory runs during registration.

For simple cases, pass a finished widget instead:

```cpp
app.toolWindowManager().registerToolWindow(descriptor, new QLabel("Hello"));
```

### Ownership

The Tool Window Manager owns the content: the widget a factory returns, or the one you pass in. Don't give it a parent and don't delete it. It is destroyed when the Tool Window is unregistered or the main window goes away. If a registration is refused, a passed-in widget is deleted right away.

---

## The title bar

Each Tool Window has a title bar with, from left to right: its title, your **title actions**, the "⋮" **options button** and the "—" hide button. The hide button's tooltip names the current shortcut of Hide Active Tool Window ("Hide (Shift+Escape)", see [The Window menu](#the-window-menu)) and follows changes in the Keymap.

The options button and a right-click on the title bar open the same **options menu**: your entries first, then a separator, then aIDE's entries, **View Mode** (see [View Modes](#view-modes)), **Move To** (the other five places), **Resize** (the four Stretch commands, acting on this Tool Window and showing the Window menu's shortcuts), **Remove from Sidebar** (see [Removing from the bar](#removing-from-the-bar)) and **Help** (only when the Tool Window has a Help Topic and help is available, see [Help](#help)).

The user can drag a Tool Window by its title bar, but only onto the six places (ADR 0002). ADS's own dragging, floating and docking stay off, so a Tool Window can never end up in the central area or in a free-form split. A drop near the left, right or bottom edge of the docking area moves the Tool Window to that Anchor; which half of the edge decides the Split. A drop anywhere else does nothing. After a drop, `anchor()` and `split()` report the new place, the Tool Window stays visible and becomes the Active Tool Window, and the one that was visible at the target place is hidden (`toolWindowHidden`).

### Extending the title bar

Both extension points take a registered Tool Window ID; register the Tool Window first.

```cpp
auto& manager = app.toolWindowManager();
const aide::HierarchicalId project{"Project"};

// A button before the options button. The Tool Window takes ownership.
auto* refresh = new QAction(QIcon::fromTheme("view-refresh"), tr("Refresh"));
QObject::connect(refresh, &QAction::triggered, projectTree,
                 &ProjectTree::reload);
manager.addTitleAction(project, refresh);

// Entries at the top of the options menu.
auto* options = manager.optionsMenu(project);
options->menu()->addAction(tr("Collapse All"), projectTree,
                           &ProjectTree::collapseAll);
```

- `addTitleAction(id, action)` adds a button that shows the action's icon (its text without one) and its tooltip, which is the text unless you set one. Title actions appear in the order you add them. The Tool Window owns the action and destroys it when it is unregistered. For an unregistered ID it returns `false` and deletes the action.
- `optionsMenu(id)` returns a `MenuContainerInterface*`, like the ActionRegistry's menus. Add actions or submenus to its `menu()`; they show above aIDE's entries every time the options menu opens. The container belongs to the Tool Window and is gone after unregistering. For an unregistered ID it returns `nullptr`.

### Moving from code

`moveTo(id, anchor, split)`, or `moveTo(id, place)` with a `ToolWindowPlace`, moves a Tool Window like a drop or Move To does, except that it doesn't move the keyboard focus. A visible Tool Window stays visible and hides the one visible at its new place; a hidden one stays hidden and appears at the new place the next time it is shown. The manager emits `toolWindowMoved(aide::HierarchicalId)`, whether the user or your code moved it.

### View Modes

A Tool Window's **View Mode** (`aide::ToolWindowViewMode` in `<aide/toolwindowdescriptor.hpp>`) decides how it is presented. Users pick it in the options menu's View Mode submenu or in Window ▸ Active Tool Window ▸ View Mode; code calls `setViewMode(id, mode)` and reads `viewMode(id)`.

| Mode | Presentation |
|---|---|
| `DockPinned` | docked at its place, the default |
| `DockUnpinned` | slides over the central area from its edge and hides itself when the keyboard focus leaves it; its bar button stays and toggles it |
| `Float` | a separate window that stays above the main window |
| `Window` | an ordinary top-level window, which can go behind the main window |

A Tool Window keeps its Anchor and Split in every mode, so its bar button, Move To and the one-visible-per-Split rule work as for a docked one: showing another Tool Window of the same Split hides a floating one. Changing the mode of a visible Tool Window presents it the new way at once and keeps its focus; a hidden one gets the new mode the next time it is shown. The manager emits `toolWindowViewModeChanged(aide::HierarchicalId)`. The mode is saved with the arrangement and remembered across unregistering.

Floating windows (`Float`, `Window`) can't be docked by dragging them; closing one hides the Tool Window. They carry the main window's shortcuts, including Context Help and the activate actions. Resize and Maximize Tool Window act on `DockPinned` Tool Windows only; switching the View Mode of a maximized one restores its size first.

---

## Tool Window Bars

aIDE puts a **Tool Window Bar** along the left, right and bottom edge of the main window, around the docking area. Each bar has a button for every Tool Window on its Anchor: the Primary Split's buttons first (top, or left on the bottom bar), then a separator, then the Secondary Split's. The separator shows only when both Splits have buttons, and a bar only when it has any. Buttons follow registration order within a Split, and appear and disappear as you register and unregister Tool Windows.

A button shows the descriptor's icon at 22×22 pixels, or the title's first letter. Its tooltip is the title plus the activate action's current shortcut ("Project (Alt+1)"), and it follows Keymap changes. Buttons are flat and centered in the bar. A button is highlighted (checked) in a neutral tone while its Tool Window is visible, however that came about: a click, the shortcut, the hide button or a call from code. The Active Tool Window's button uses the palette's highlight colour instead.

A left click toggles the Tool Window: a hidden one is activated (shown and focused), a visible one is hidden. Bar buttons never take the keyboard focus. A right click does nothing; bars have no context menu.

### Removing from the bar

**Remove from Sidebar** in the options menu hides the Tool Window and takes its button off the bar; `isRemovedFromBar(id)` then returns `true`. The Left bar always ends with the **More Tool Windows** button ("⋯"), so it stays visible even without Tool Window buttons. Its menu lists the removed Tool Windows by their activate actions, with icon and shortcut, sorted by title, or a disabled "No hidden tool windows" entry.

Activating a removed Tool Window, from that menu, its shortcut or `activate()`, puts its button back on the bar of its Anchor and Split, which removal doesn't change. `show()`, `hide()` and `moveTo()` leave the removed state alone. The removed state is saved with the arrangement and remembered across unregistering.

---

## Activating, showing and hiding

Every registered Tool Window gets an **activate action** in the ActionRegistry, so it appears in the Keymap. Its ID is the Tool Window ID under `CONSTANTS().WINDOW_TOOL_WINDOWS`: Tool Window ID `Project` gets `Main Menu/Window/Tool Windows/Project`. The Keymap shows the ID's levels, so choose levels that read well there. The action's shortcut works anywhere in the main window.

The action calls `activate()`, which does what a user most likely wants next:

- hidden: show it and move the keyboard focus into it;
- visible but without focus: move the focus into it;
- focused: hide it.

The focus goes to the content if it accepts focus, otherwise to its first child that does. Hiding a Tool Window that has the focus, in any way, moves the focus to the central widget (or its first child that accepts focus), so it doesn't land in another Tool Window.

From code you can also call `show()` (show without focusing) and `hide()`. Every function taking a Tool Window ID ignores IDs that are not registered.

### The Window menu

With the feature on, aIDE adds a **Window** menu between View and Help. Its entries are registered actions, so they appear in the Keymap, and each one is disabled while it doesn't apply:

| Entry | Action ID | Default shortcut | Does |
|---|---|---|---|
| Layouts ▸ Default | `CONSTANTS().LAYOUTS_DEFAULT` | none | `applyDefaultLayout()`; checked when it was applied last |
| Layouts ▸ Custom ▸ *name*, Rename ▸ *name*, Delete ▸ *name* | `CONSTANTS().LAYOUTS_CUSTOM`, `LAYOUTS_CUSTOM_RENAME` and `LAYOUTS_CUSTOM_DELETE`, each plus the layout name as the last level | none | `applyLayout()`, `renameLayout()` (asks for the new name), `deleteLayout()`; the applied layout is checked |
| Layouts ▸ Save Current Layout as New… | `CONSTANTS().LAYOUTS_SAVE_AS_NEW` | none | asks for a name, then `saveLayoutAs()` |
| Active Tool Window ▸ Hide Active Tool Window | `CONSTANTS().ACTIVE_TOOL_WINDOW_HIDE` | Shift+Escape | hides `activeToolWindow()` |
| Active Tool Window ▸ Hide Side Tool Windows | `CONSTANTS().ACTIVE_TOOL_WINDOW_HIDE_SIDE` | none | hides the visible Left and Right Tool Windows |
| Active Tool Window ▸ Hide Bottom Tool Windows | `CONSTANTS().ACTIVE_TOOL_WINDOW_HIDE_BOTTOM` | none | hides the visible Bottom Tool Windows |
| Active Tool Window ▸ Hide All Windows | `CONSTANTS().ACTIVE_TOOL_WINDOW_HIDE_ALL` | Ctrl+Shift+F12 | hides every visible Tool Window |
| Active Tool Window ▸ Jump to Last Tool Window | `CONSTANTS().ACTIVE_TOOL_WINDOW_JUMP_TO_LAST` | F12 | activates the last Active Tool Window, even after it was hidden; leaves a focused one as it is |
| Active Tool Window ▸ Maximize Tool Window | `CONSTANTS().ACTIVE_TOOL_WINDOW_MAXIMIZE` | Ctrl+Shift+' | gives the Active Tool Window most of the main window; again, or hiding it, restores its previous size |
| Active Tool Window ▸ View Mode ▸ Dock Pinned … Window | `CONSTANTS().ACTIVE_TOOL_WINDOW_VIEW_MODE_DOCK_PINNED`, `_DOCK_UNPINNED`, `_FLOAT`, `_WINDOW` | none | `setViewMode()` for the Active Tool Window; its current mode is checked |
| Active Tool Window ▸ Move To ▸ Left Top … Bottom Right | `CONSTANTS().ACTIVE_TOOL_WINDOW_MOVE_TO_LEFT_TOP` … `_BOTTOM_RIGHT` | none | `moveTo()` for the Active Tool Window; its current place is disabled |
| Active Tool Window ▸ Resize ▸ Stretch to Left, Right, Top, Bottom | `CONSTANTS().ACTIVE_TOOL_WINDOW_STRETCH_LEFT`, `_RIGHT`, `_TOP`, `_BOTTOM` | Ctrl+Shift+Left, Right, Up, Down | moves an edge of the Active Tool Window in that direction: across its Anchor, the edge facing the central area; along it, the edge to the other Split |
| Tool Windows ▸ *title* | the Tool Window's activate action | the descriptor's | `activate()`; lists every registered Tool Window, in registration order |

The hide button's tooltip in every title bar shows the shortcut of Hide Active Tool Window, which hides the Tool Window the user is working in. The Window menu is not created with the feature off, so it leaves no trace in the menu bar or the Keymap.

### Queries and signals

| Query | Returns |
|---|---|
| `isRegistered(id)`, `toolWindows()` | registration state, the IDs in registration order |
| `isVisible(id)` | whether it is shown |
| `activeToolWindow()` | the **Active Tool Window**: the visible Tool Window that has the keyboard focus or last had it; empty after it was hidden |
| `place(id)`, or `anchor(id)` and `split(id)` | its current place |
| `viewMode(id)` | its View Mode |
| `isRemovedFromBar(id)` | whether the user removed it from its Tool Window Bar |

The manager emits `toolWindowShown(aide::HierarchicalId)`, `toolWindowHidden(aide::HierarchicalId)`, `activeToolWindowChanged()`, `toolWindowMoved(aide::HierarchicalId)`, `toolWindowViewModeChanged(aide::HierarchicalId)` and `layoutsChanged()` for user actions (hide button, shortcut, focus) and for calls from code alike. Connect to them pointer-to-member:

```cpp
QObject::connect(&app.toolWindowManager(),
                 &aide::ToolWindowManagerInterface::toolWindowShown,
                 myReceiver, &MyReceiver::onToolWindowShown);
```

`HierarchicalId` has no default constructor, so `QVariant::value<aide::HierarchicalId>()` does not compile; in a `QSignalSpy`, read the argument through `QVariant::constData()`.

---

## Unregistering

```cpp
app.toolWindowManager().unregisterToolWindow(aide::HierarchicalId("Project"));
```

Unregistering hides the Tool Window (emitting `toolWindowHidden` if it was visible), destroys its content and removes its activate action. A shortcut the user assigned stays in the Keymap settings.

The manager remembers the Tool Window's Anchor, Split, View Mode, visibility, size and whether it was removed from its bar. Registering the same ID again, for example when a plugin is turned back on, restores them instead of the descriptor's defaults, in this session or a later one (see below).

A [Plugin](../plugins/index.md) registers its Tool Windows through `PluginContext::toolWindows()`, under IDs that start with its Plugin ID. When it stops, aIDE unregisters them for it, so their place is kept for when the Plugin runs again (see [Plugin Context](../plugins/writing-a-plugin.md#plugin-context)).

---

## Saving the arrangement

aIDE saves the working Tool Window arrangement shortly after every change (half a second after the last one, so a drag is written once) and when the application quits, and restores it on the next start. A crash loses at most that last half second. No code is required. For each Tool Window ID it stores the Anchor, Split, View Mode, visibility, whether it was removed from its bar, and size (width at Left and Right, height at Bottom). The size includes the user's Resize commands; a maximized Tool Window is stored with its size from before Maximize. The stored state of an ID is applied when that ID is registered, so it doesn't matter whether you register at startup or later, and it wins over the descriptor's defaults.

- IDs that aren't registered in a session keep their stored state, so a Tool Window of a disabled plugin returns to its place when the plugin comes back. Keep Tool Window IDs stable across releases for this.
- The data is versioned. Unreadable or incompatible data is ignored with a warning in the log, and every Tool Window starts with its descriptor's defaults (the Default arrangement).
- It lives in the unversionable settings store under `State/ToolWindows`, next to the main window's geometry. ADS's own `saveState()` is not used.

### Tool Window Layouts

The user saves and applies named Tool Window Layouts in Window ▸ Layouts. The same operations are on the manager:

```cpp
auto& toolWindows = app.toolWindowManager();
toolWindows.saveLayoutAs("Debugging");   // false for an empty or taken name
toolWindows.applyLayout("Debugging");    // false if there is no such layout
toolWindows.applyDefaultLayout();        // every Tool Window's descriptor defaults
toolWindows.renameLayout("Debugging", "Debug");
toolWindows.deleteLayout("Debug");
toolWindows.layouts();                   // names, in the order they were saved
toolWindows.appliedLayout();             // the saved layout applied last, if any
toolWindows.isDefaultLayoutApplied();
```

- A layout stores the same per-ID state as the working arrangement, including the entries of IDs that aren't registered. Applying it gives every Tool Window the layout's state, and its descriptor's defaults when the layout doesn't know it; unregistered IDs get the layout's state when they are registered.
- Applying a layout doesn't bind later changes to it; only `saveLayoutAs()` stores an arrangement.
- Names are trimmed and must be unique. Each saved layout's Custom, Rename and Delete entries are registered actions under an ID ending in its name (a "/" in the name becomes "∕", U+2215, so the name stays one level), so the user can bind them in the Keymap. They are registered and unregistered as layouts are saved, renamed and deleted; a shortcut the user gave a layout is kept across restarts and follows a rename, and deleting the layout forgets it.
- The manager emits `layoutsChanged()` after a layout is saved, renamed or deleted.
- Layouts are saved right away, as versioned JSON, in the unversionable settings store under `State/ToolWindowLayouts`. Unreadable data is ignored with a warning, which starts without saved layouts.

---

## Appearance settings

With the feature on, the built-in Appearance settings page gets a **Tool Windows** section. The end user tunes the bars and the docking layout there; no client code is involved. The options take effect when the page is applied, also on the Tool Windows shown at that moment, and are stored in the versionable settings store under `Appearance/ToolWindows/`:

| Option | Key | Default | Effect |
|---|---|---|---|
| Show tool window bars | `ShowBars` | on | Off hides all three Tool Window Bars. Activate actions, their shortcuts and the Window menu keep working. |
| Show tool window names | `ShowNames` | off | Bar buttons show the title under the icon (the full title instead of the first letter without an icon). |
| Side-by-side layout on the left | `SideBySideLeft` | off | Left's Splits sit next to each other, Primary at the window edge, instead of stacked. |
| Side-by-side layout on the right | `SideBySideRight` | off | The same for Right. |
| Widescreen tool window layout | `Widescreen` | off | Left and Right span the full height and Bottom sits between them, instead of Bottom spanning the full width. |
| Remember size for each tool window | `RememberSizePerToolWindow` | on | Off makes the Tool Windows of a place share one size: a Tool Window shows at the size the last one shown there had. |

Anchors and Splits don't change with these options: a Tool Window at Left/Secondary stays there, only where that place is drawn changes.

---

## Help

A Tool Window's Help Topic (`setHelpTopic()`) is used in three places:

- **Help** in its options menu opens the topic's page. The entry appears only when help is active and the topic is not disabled.
- **Context Help** with the focus anywhere in the Tool Window opens the topic, unless a widget inside the content has a topic of its own (`aide::setHelpTopic()` on a child wins, as everywhere).
- `Application::declaredHelpTopics()` lists the topics of all registered Tool Windows, so your [help coverage test](../help/coverage-test.md) catches a missing page. Register your Tool Windows before you collect the list.

The End-User Help page `tool-windows.md` explains opening and hiding Tool Windows to your users. Add a stub for it to your help site like for the other aIDE pages; see [Building the Help Site](../help/help-site.md).

---

## Built-in Tool Windows

aIDE ships ready-made Tool Windows. Each is turned on with one call on `Application`, which returns `false` (registering nothing) when Tool Windows are off or the window is already registered. Built-in Tool Windows have **no default shortcut**, so you pick one that doesn't clash with your own; pass it, and any other placement, as `aide::BuiltInToolWindowOptions` (`<aide/builtintoolwindows.hpp>`). Options you leave unset keep the built-in's defaults:

```cpp
#include <aide/builtintoolwindows.hpp>

app.enableNotificationsToolWindow(
    aide::BuiltInToolWindowOptions{}
        .setDefaultPlace(aide::ToolWindowAnchor::Right,
                         aide::ToolWindowSplit::Primary)
        .setInitiallyVisible(false)
        .setDefaultShortcut(QKeySequence(Qt::ALT | Qt::Key_2)));
```

`BuiltInToolWindowOptions` offers `setDefaultPlace()`, `setInitiallyVisible()`, `setInitialSize()` and `setDefaultShortcut()`, with the same meaning as on `ToolWindowDescriptor`. The title, icon, Tool Window ID and Help Topic are aIDE's. The IDs and Help Topics are stable public API, so don't register a Tool Window of your own under them:

| Built-in | Enable with | Tool Window ID | Help Topic | Defaults |
|---|---|---|---|---|
| Notifications | `enableNotificationsToolWindow()` | `aide::notificationsToolWindowId()` (`Notifications`) | `aide::notificationsToolWindowHelpTopic()` (`notifications-tool-window`) | Right, Primary, hidden |
| Log | `enableLogToolWindow()` | `aide::logToolWindowId()` (`Log`) | `aide::logToolWindowHelpTopic()` (`log-tool-window`) | Bottom, Primary, hidden |

Like any Tool Window, a built-in one is moved, shown, hidden and unregistered through `app.toolWindowManager()` with its ID, and its Help Topic appears in `declaredHelpTopics()`. Add a stub for its End-User Help page (`notifications-tool-window.md`, `log-tool-window.md`) to your help site.

### Notifications

The Notifications Tool Window shows the notification log. Its bell icon is the icon theme's `notifications` icon; an icon theme of your own should provide one, like [demo-blue does](../core/appearance.md#icons). Its content is the Notification view that `mainWindow()->notificationLogView()` returns, so the view's settings links still open the built-in Notifications settings page. The view's **Notification Settings…** action is in the options menu. Without Tool Windows the accessor works as before: the view stays hidden until you place it yourself (see [Notifications](../core/notifications.md#notification-log-view)).

The view moves into the Tool Window the first time the window is shown. Unregistering the Tool Window destroys it, and `notificationLogView()` returns `nullptr` until the Notifications Tool Window is enabled and shown again, which creates a new view.

### Log

The Log Tool Window shows the application log live, from the process-wide [Qt log sink](../core/logging.md#showing-log-records-in-qt-widgets) that aIDE attaches to every logger `LoggerFactory` creates (the application logger and those from `Application::logger(name)`). When it is first shown it lists every record the sink has buffered since startup (the last 10,000), then appends new ones as they are logged, from any thread. It keeps at most 10,000 records itself and drops the oldest first. Records of an spdlog logger that aIDE didn't create appear only if you attach `LoggerFactory::logSink().spdlogSink()` to it; the log file of earlier sessions is never read.

Each row shows the time, level, logger name and message. The user can pick a minimum level (Trace to Critical), and an **Auto-scroll** check box keeps the newest record in view. Scrolling away from the end turns auto-scroll off, so the rows stay put while the user reads; scrolling back to the end, or checking the box, turns it on again.

```cpp
app.enableLogToolWindow(
    aide::BuiltInToolWindowOptions{}
        .setInitiallyVisible(true)
        .setDefaultShortcut(QKeySequence(Qt::ALT | Qt::Key_3)));
```
