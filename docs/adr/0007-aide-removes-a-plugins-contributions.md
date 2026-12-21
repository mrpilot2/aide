# aIDE removes a plugin's contributions, not the plugin

A plugin doesn't get the `aide::Application` but a narrower Plugin Context, and aIDE records everything the plugin adds through it: actions, menu entries, Tool Windows, settings pages, Themes, the plugin's translations, declared Help Topics and so on. When the plugin stops or fails to start, aIDE removes all of it. Plugins can be disabled without a restart, so a single forgotten menu entry would otherwise call into a plugin object that no longer exists.

## Considered Options

- **The plugin cleans up after itself**, as in Qt Creator: needs no bookkeeping in aIDE, but every plugin has to get it right, including after a start that failed halfway.
- **Hand out the whole `aide::Application`**: nothing new to design, but aIDE can't tell which plugin made a call, and plugins get functions meant for the client, such as switching the Theme.

## Consequences

- Every registry needs a removal function. These are public, so clients can use them too.
- Plugins add to existing menus through the Plugin Context instead of getting the `QMenu`, because aIDE can only remove what it saw being added.
- Plugins still clean up what aIDE can't see: threads, timers, connections and their own windows.
- The Plugin Context guides authors but is no security barrier: plugin code can still reach the application through `qApp`, which is unsupported.
