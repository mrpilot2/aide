# Plugins

Plugins add features to the application. The **Plugins** page of the Settings
dialog lists every plugin that the application found when it started, shows
whether it runs and, if it doesn't, why not, and lets you enable and disable
plugins.

## Open the page

1. Choose the **Settings** action. It is usually in the **File** menu.
2. In the Settings dialog, select **Plugins**.

## The plugin list

The list on the left has these sections:

- **Needs attention** comes first. It holds every plugin that can't run for a
  reason other than being disabled: plugins that failed, are invalid or are
  incompatible, plugins that need another plugin that doesn't run, and
  plugins that the application requires but can't find.
- The plugin groups follow in alphabetical order. A plugin names the group it
  belongs to, for example the tools for one kind of file.
- **Other** comes last, with the plugins that name no group.

Each row shows a check box, the plugin's name, version and vendor, and below
them its
status, for example "Running" or "Not running — Needs Charts, which is
disabled". The colour of the status tells running plugins, disabled plugins
and problems apart at a glance. A plugin that is listed under its file name
has no usable name.

A **changed, not applied** tag marks a plugin whose check box you changed
without applying the change yet, and a **restart required** tag a plugin whose
change takes effect only after a restart.

A **Required by** tag marks a plugin that the application needs. "Required by
the application" means that the application itself requires it; "Required by"
followed by plugin names means that those required plugins need it. A
required plugin runs even if it was disabled. Its check box is checked and
can't be changed.

## Plugin states

| Status | Meaning |
|---|---|
| **Running** | The plugin runs. |
| **Disabled** | The plugin doesn't run because it is disabled. |
| **Not running** | The plugin should run, but can't; the reason follows, for example a plugin it needs that is disabled or missing. |
| **Failed** | The plugin couldn't be loaded, started or stopped. The application tries again at its next start. |
| **Invalid** | The plugin's files are broken or incomplete, or two plugins are installed in one folder. The application never runs it. |
| **Incompatible** | The plugin was built for another version of the application, or the application refuses it. Install a version of the plugin that matches the application. |

A plugin that the application requires but can't find is listed as "Not
running — Not installed". A plugin that you chose to skip after a crash is
listed as "Not running — Skipped after a crash" until the application starts
again.

## Enable or disable a plugin

1. Select or clear the check box in the plugin's row, or the **Enabled** check
   box above its details.
2. Choose **Apply** or **OK** to make the change. **Cancel** discards it.

Until you apply them, an information banner above the list counts your
changes, and each changed plugin is tagged "changed, not applied". The
application keeps your choice when it restarts.

Some changes affect other plugins, so the page asks before it makes them:

- Disabling a plugin that other running plugins need also stops those plugins,
  for example "Disabling Charts also stops Pie." They stay enabled and start
  again as soon as you enable the plugin they need.
- Enabling a plugin that needs disabled plugins asks "Also enable …?" for them.
  Plugins it needs that can't run at all, for example because they aren't
  installed, are listed as "These can't run: …".

Confirm to change all of them; cancel to leave the check box as it was.

Applied changes take effect immediately: a disabled plugin stops, and an
enabled plugin starts. If a plugin fails to start, the page shows its error at
once. A plugin that uses another one only if it is there restarts when you
enable or disable that other plugin.

## When a restart is required

A change takes effect only after a restart of the application when a plugin it
affects says that it starts and stops only with the application, or when a
plugin can't stop right now, for example while it is saving a file. Then the
application changes none of the affected plugins: it saves your choices, tags
the plugins "restart required" and tells you why.

A warning banner above the list names the plugins that need a restart. If the
application can restart itself, the banner has a **Restart Now** button;
otherwise quit and start the application yourself. If you switch a choice back
before restarting, its "restart required" tag disappears.

## Crash recovery

If the application closes unexpectedly while a plugin is starting, stopping or
doing other work for the application, the application names that plugin the
next time it starts, before it starts any plugin. For each plugin it names,
choose one of these:

| Choice | Effect |
|---|---|
| **Disable** | The plugin doesn't run until you enable it again on the Plugins page. This is the default. |
| **Skip this time** | The plugin doesn't run until the application starts again, or until you disable and enable it again on the Plugins page; plugins that need it don't run either. It stays enabled. |
| **Keep enabled** | The plugin runs as usual. Choose this if you think that the plugin wasn't the cause, for example after a power cut. |

Choose **Continue** to go on. A plugin that the application requires can't be
disabled: you can only skip it this time or keep it.

If the plugin has been updated since, the application asks nothing and starts
the new version.

## Start without plugins

If a plugin keeps the application from starting at all, start the application
without plugins. How you do this depends on the application, for example with a
command-line option. Then no plugin runs, not even the ones the application
requires, and the application asks nothing about earlier crashes.

The Plugins page shows a banner that says that the application started without
plugins. You can still enable and disable plugins there: your changes are saved
and tagged "restart required", and they take effect when you start the
application normally again.

## Plugin details

Select a plugin to see its details on the right: its status and tags, its
description, version, vendor, group and plugin ID, the plugins it depends on
with the status of each one (optional ones are marked), the plugins that use
it, links to its project and documentation pages, its copyright, its license,
and the file of the plugin on disk. For an invalid or incompatible plugin, the
details also list every problem that was found. A note says when enabling or
disabling the plugin takes effect only after a restart.

## Find a plugin

Type into the search field above the list to show only the plugins whose name,
plugin ID, vendor, group, description or file name contains every word you
typed. Clear the field to show all plugins again.

The search field at the top of the Settings dialog finds the Plugins page by
the names of its plugins.

## When the list changes

The application looks for plugins only when it starts, so a plugin that you
install or remove appears or disappears after a restart. While the page is
open, it updates whenever a plugin starts, stops or fails, and keeps the
changes you haven't applied yet.
