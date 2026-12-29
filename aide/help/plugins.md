# Plugins

Plugins add features to the application. The **Plugins** page of the Settings
dialog lists every plugin that the application found when it started, shows
whether it runs and, if it doesn't, why not.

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

Each row shows the plugin's name, version and vendor, and below them its
status, for example "Running" or "Not running — Needs Charts, which is
disabled". The colour of the status tells running plugins, disabled plugins
and problems apart at a glance. A plugin that is listed under its file name
has no usable name.

A **Required by** tag marks a plugin that the application needs. "Required by
the application" means that the application itself requires it; "Required by"
followed by plugin names means that those required plugins need it. A
required plugin runs even if it was disabled.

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
running — Not installed".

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
open, it updates whenever a plugin starts, stops or fails.
