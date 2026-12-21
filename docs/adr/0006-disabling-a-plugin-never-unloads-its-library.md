# Disabling a plugin never unloads its library

Users can disable most plugins without a restart, but aIDE then only stops the plugin and destroys its object; the library stays in memory until the application exits. Unloading native code is unreliable: some platforms ignore the request, and where it works, a leftover callback, queued event or registered meta type crashes the application.

## Considered Options

- **Unload on disable**: frees the memory and allows replacing the library file, but one leftover reference in any plugin can crash the whole application.
- **Always restart**, as Qt Creator does for disabling: the simplest and safest, but it interrupts the user for plugins that can stop cleanly. Authors can still ask for it per plugin.

## Consequences

- Enabling a plugin again creates a new plugin object, but static variables in its library keep their values.
- A library file replaced on disk takes effect only after a restart.
