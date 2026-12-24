# aIDE

A C++/Qt framework library that client applications build on to get IDE-style infrastructure: actions, settings, key bindings, logging, help.

## Language

### Application

**Close Check**:
A question the client application or a **Plugin** has aIDE ask before the application closes, answered with "go on" or "stay open", for example because of unsaved work.
_Avoid_: Close guard, veto, exit confirmation (aIDE's own final "Are you sure you want to exit?")

### Crash Handling

**Crash**:
The application ending because of a fault it can't continue from, including an exception that nothing handled; a hang is not a Crash.
_Avoid_: Internal error, fatal error, unexpected exit

**Crash Report**:
The description of one **Crash** that the user can read and choose to file on the client application's issue tracker; it names the **Crash Suspect** if there is one.
_Avoid_: Bug report (for what a user writes without a Crash), crash dump, error report

**Crash Reporter**:
The separate program that shows the user a **Crash Report** right after a **Crash** and offers to file it; shipped with the client application and carrying its name and look.
_Avoid_: Crash handler (for the program), crash dialog (for the program)

### Appearance

**Theme**:
A named, selectable look for the whole application, defined by its Color Scheme, its Design Tokens and an icon theme; aIDE ships Light, Dark and System, and clients may register more.
_Avoid_: Skin, style, palette (for the theme itself)

**Color Scheme**:
Whether a Theme is light or dark, declared by the Theme itself; decides the fallback values of Design Tokens the Theme does not set.
_Avoid_: Mode, brightness

**Design Token**:
A named visual value a Theme defines (a colour such as `accent` or a severity colour, or a metric such as `radius-control`), from which everything the application renders is derived. Fonts are not Design Tokens.
_Avoid_: Palette role, colour constant

**Client Token**:
A Design Token defined by a client application rather than by aIDE, given one value per Color Scheme and optionally overridden by a Theme.
_Avoid_: Custom token, consumer token, extra colour

**System Theme**:
The built-in Theme that follows the operating system's light/dark preference, using the Light or Dark Design Tokens; Light when the OS reports no preference.
_Avoid_: Native theme, platform theme

### Help

**Help Topic**:
A unit of end-user help tied to a part of the UI, such as a settings page.
_Avoid_: Help page (for the identifier), help entry, help section

**Help Topic ID**:
The identifier a subsystem declares for its Help Topic; a relative path that, unless the client remaps it, is the topic's location under the Help Base URL (e.g. `keymap`, `settings/keymap`).
_Avoid_: Help slug, help path, help key

**Help Base URL**:
The root URL of the web help of a client application or of a **Plugin**; a Help Topic resolves to its owner's base plus its Help Topic ID.
_Avoid_: Help root, docs URL

**Help Page**:
The rendered web page a resolved Help Topic URL shows in the browser.
_Avoid_: Help Topic (for the page itself)

**Context Help**:
Opening the Help Topic of whatever the user is working in, found from the focused part of the UI outward; falls back to Help Contents when nothing there has a topic.
_Avoid_: F1 help (the key can be remapped), contextual help

**Help Contents**:
The entry point of a client's End-User Help, the page at the Help Base URL itself; not a Help Topic.
_Avoid_: Help index, help home

**End-User Help**:
Help content written for the users of a client application, distinct from the Developer Guide.
_Avoid_: User docs, manual

**Developer Guide**:
Documentation for developers building client applications on aIDE, and for authors of **Plugins** for those applications.
_Avoid_: Docs, help

### Plugins

**Plugin**:
A separately built extension of a client application, found in one of the client's install locations, that the user can enable or disable; it contributes to aIDE's interaction points and may depend on other **Plugins**.
_Avoid_: Extension, add-on, module

**Install Location**:
A folder the client application names, in which aIDE looks for **Plugins**, one folder per **Plugin**.
_Avoid_: Plugin path, plugin directory, search path

**Plugin Descriptor**:
What a **Plugin** declares about itself, such as its **Plugin ID**, name, version and vendor; readable without running the **Plugin**.
_Avoid_: Manifest, plugin metadata, plugin info

**Plugin ID**:
The dot-separated identifier of a **Plugin** (e.g. `com.acme.myplugin`), unique and never changed once published, so stored choices and other **Plugins** can refer to it.
_Avoid_: Plugin name, plugin key

**Plugin Group**:
The heading under which related **Plugins** are listed together (e.g. Build Tools), named by the **Plugin** itself.
_Avoid_: Category, plugin type

**Enabled Choice**:
The user's saved decision whether a **Plugin** should run; kept when the **Plugin** is missing, incompatible or fails to start.
_Avoid_: Plugin state, active flag, activation

**Required Plugin**:
A **Plugin** that the client application makes run whatever the user's **Enabled Choice** is, and that the user can't disable.
_Avoid_: Mandatory plugin, core plugin, locked plugin

**Plugin State**:
What has become of a **Plugin** in the current session (invalid, incompatible, not running, running or failed); it can differ from the **Enabled Choice**, for example until a restart.
_Avoid_: Status, enabled state

**Service**:
An interface that the client application or a **Plugin** publishes for **Plugins** to look up and use, such as access to the open document.
_Avoid_: Extension point, interaction point, plugin API

**Plugin Context**:
What a **Plugin** is given when it starts: its own **Plugin Descriptor**, log and settings, and access to everything it may contribute to or use. Whatever a **Plugin** adds through it is removed when the **Plugin** stops.
_Avoid_: Plugin host, plugin environment, application (for what a plugin receives)

**Plugin SDK**:
What a client application ships to **Plugin** authors: the headers of its **Services**, its application ID and its **Plugin API Version**, tied to the matching aIDE and Qt.
_Avoid_: Plugin API (for the package), devkit, headers package

**Plugin Test Host**:
A minimal application that **Plugin** authors and client applications use in automated tests to start real **Plugins** against test stand-ins for the client's **Services**, and then check their **Plugin States** and contributions.
_Avoid_: Fake plugin context, test application, plugin harness

**Registration**:
Something a **Plugin** has added to a **Service**, such as a file importer, that is undone when the **Plugin** lets go of it, at the latest when the **Plugin** stops.
_Avoid_: Subscription, hook

**Plugin API Version**:
The version a client application declares for what it offers to **Plugins**; a **Plugin** built for a different one is incompatible.
_Avoid_: Application version, plugin version, Service version

**Plugin Dependency**:
Another **Plugin**, named by its **Plugin ID** and a version range, without which a **Plugin** does not run; the dependent keeps its **Enabled Choice** and runs again once the dependency does.
_Avoid_: Requirement, prerequisite, required plugin (that is the client's lock)

**Optional Dependency**:
A **Plugin Dependency** that a **Plugin** uses when it runs and does without otherwise.
_Avoid_: Soft dependency, weak dependency

**Crash Suspect**:
A **Plugin** whose code aIDE was running when the application last closed unexpectedly; at the next start the user decides whether to disable it, skip it once or keep it.
_Avoid_: Faulty plugin, crashed plugin

**Start Without Plugins**:
A session in which aIDE starts no **Plugin**, **Required Plugins** included, and changes no **Enabled Choice**.
_Avoid_: Safe mode

### Tool Windows

**Tool Window**:
A dockable panel with a title bar that surrounds the client's central area, identified by a **Tool Window ID**; contributed by the client or built into aIDE.
_Avoid_: Dock widget, panel, pane, view (for the container)

**Tool Window ID**:
The hierarchical identifier of a **Tool Window** (e.g. `aide.toolwindow.notifications`), stable across sessions so layouts, shortcuts and settings can refer to it.
_Avoid_: Tool window name, dock name

**Tool Window Manager**:
The registry through which a client adds and removes **Tool Windows** and that knows where each one is placed.
_Avoid_: Tool manager, dock manager

**Anchor**:
The main-window edge a **Tool Window** belongs to: Left, Right or Bottom.
_Avoid_: Side, dock area, position

**Split**:
The primary or secondary half of an **Anchor**; together with the **Anchor** it is one of the six places a **Tool Window** can live.
_Avoid_: Slot, group, sub-area

**Tool Window Bar**:
The strip of **Tool Window** buttons along a main-window edge, one per **Anchor**.
_Avoid_: Sidebar, stripe, tool bar

**View Mode**:
How a **Tool Window** is presented relative to the central area, for example docked in its **Anchor** or floating.
_Avoid_: Display mode, dock state

**Tool Window Layout**:
A named, saved arrangement of all **Tool Windows**: their **Anchors**, **Splits**, **View Modes**, visibility and sizes.
_Avoid_: Perspective, workspace, dock state

**Active Tool Window**:
The **Tool Window** that currently has keyboard focus, or last had it.
_Avoid_: Current tool window, focused dock
