# One plugin the client names may own the central widget

A Plugin Context leaves the central widget to the client (ADR 0007), which rules out applications made only of plugins, where one plugin builds the main window's content, as in Qt Creator. So the client may name one plugin, the Central Widget Plugin, with `ApplicationConfig::setCentralWidgetPlugin()`, which also makes it a Required Plugin; only that plugin's `PluginContext::setCentralWidget()` succeeds. aIDE removes its widget when the plugin stops, as it does with every other contribution, and puts the client's central widget back.

## Considered Options

- **Every Required Plugin may set it**: needs no new rule, but a client requires several plugins, and their required dependencies are required too; the last one to start would win, and the start order would decide.
- **First come, first served**, like settings page groups and Theme names: no conflict at run time, but which plugin wins still depends on the start order, and the client doesn't decide.
- **The client publishes a Service that sets it**: works without aIDE, but aIDE neither checks who calls it nor removes the widget when the plugin stops.

## Consequences

- A Required Plugin still stops: its `start()` fails, it is missing, the user skips it after a crash or starts without plugins, or the application closes. The client's central widget is shown again then, or none.
- While the plugin's widget is shown, aIDE keeps the client's one hidden. A client that sets a central widget meanwhile replaces the plugin's, which aIDE deletes, and then no longer restores its earlier one.
- Replacing the central widget keeps the Banners above it, for the client too.
