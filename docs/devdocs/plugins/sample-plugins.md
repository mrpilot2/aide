# Sample Plugins

For Plugin authors and client developers: a walk through the demo's two sample Plugins, in [`demo/plugins/`](https://github.com/mrpilot2/aide/tree/main/demo/plugins). Between them they make most kinds of contribution, all but Banners and appearance, use the demo's Service and one of each other's, and show both ways of shipping help. Their client side, the demo's Plugin SDK and configuration, is in the [Demo walkthrough](../demo/walkthrough.md#plugins).

| | **Sample** | **Sample Companion** |
|---|---|---|
| Plugin ID | `org.aide.demo.sample` | `org.aide.demo.sample-companion` |
| Folder | [`demo/plugins/sample/`](https://github.com/mrpilot2/aide/tree/main/demo/plugins/sample) | [`demo/plugins/sample-companion/`](https://github.com/mrpilot2/aide/tree/main/demo/plugins/sample-companion) |
| Shows | Actions, menus, a settings page, a Tool Window, notifications and a Close Check, the demo's Service with a Registration, a Service of its own | A Plugin Dependency and its Service, an Optional Dependency, `requiresRestart` |
| Help | Its own help site (`helpBaseUrl`) | Pages on the demo's help site |
| Built | With the demo, or as a project of its own against the installed Plugin SDK | With the demo only |

---

## Running them

Build the demo with a `*-shared-*` preset: the Plugins are written to `plugins/` next to the demo's executable, which `demoConfig()` names as the Install Location. Start the demo, and the **Demo** menu has a **Sample** and a **Sample Companion** submenu. Open **Settings → Plugins** to disable and enable them under the group **Samples**. Sample Companion declares `requiresRestart`, so switching it marks it "restart required". Disabling Sample would stop Sample Companion too, so while both run that is all or nothing: both are marked "restart required". With Sample Companion disabled, Sample stops and starts at once.

---

## Sample

### Descriptor and build

[`plugin.json`](https://github.com/mrpilot2/aide/blob/main/demo/plugins/sample/plugin.json) has every optional field except `dependencies` and `requiresRestart`: a description, the group `Samples`, copyright, license, project and docs URLs, `helpBaseUrl`, and translations of `name` and `description` for the demo's languages. It has no `version`, so `aide_add_plugin()` uses `PROJECT_VERSION` 1.0.0.

[`CMakeLists.txt`](https://github.com/mrpilot2/aide/blob/main/demo/plugins/sample/CMakeLists.txt) works both ways:

- **With the demo,** the target `AideDemo::aide_demo_plugin_sdk` exists already, and, since the target `aide_demo` exists too, `OUTPUT_DIRECTORY` puts the Plugin next to the demo's executable.
- **As a project of its own,** it calls `find_package(AideDemoPluginSdk 0.1.0 CONFIG REQUIRED)`, exactly as a Plugin author does, writes the Plugin to `<build folder>/plugins/`, and installs it with `aide_install_plugin(… DESTINATION plugins)`. Its [`CMakePresets.json`](https://github.com/mrpilot2/aide/blob/main/demo/plugins/sample/CMakePresets.json) builds it this way against an installed aIDE and demo, as the CI does, and runs its test.

### What it contributes

All of it in [`sampleplugin.cpp`](https://github.com/mrpilot2/aide/blob/main/demo/plugins/sample/src/sampleplugin.cpp):

| Contribution | How |
|--------------|-----|
| The demo's Service | `start()` finds `demo::WorkspaceService` and fails with a reason without it |
| Actions and a submenu | A **Sample** submenu in the demo's menu, whose ID `demo::demoMenuId()` comes from the Plugin SDK, with **Say Hello**, **Add Project Item** and **Post Notification**. The Plugin owns the `QAction`s as members |
| A Registration | **Add Project Item** calls `WorkspaceService::registerProjectItem()` and keeps each `aide::Registration`; `stop()` clears them, so the entries leave the Project Tool Window |
| A settings page | [`samplesettingspage.cpp`](https://github.com/mrpilot2/aide/blob/main/demo/plugins/sample/src/samplesettingspage.cpp): the greeting of **Say Hello**, in the Plugin's versionable settings |
| A Tool Window | **Sample Notes**, with a **Save Note** title action, skipped when the demo runs without Tool Windows |
| A Notification Group | Registered in `start()`; **Post Notification** posts to it |
| A Close Check | Asks to save an unsaved note before the demo closes |
| A Service of its own | `sample::NotesService`, the note, kept in the Plugin's unversionable settings by [`samplenotes.cpp`](https://github.com/mrpilot2/aide/blob/main/demo/plugins/sample/src/samplenotes.cpp) |
| Help Topics | `org.aide.demo.sample/notes` and `org.aide.demo.sample/settings`, declared in `start()` and set on the Tool Window and the settings page |
| Translations | `translations/org.aide.demo.sample_<language>.ts`, one per language of the demo |

`stop()` saves a modified note, clears the Registrations and forgets the workspace, which is valid until `stop()` returns. Everything else aIDE removes itself (see [What aIDE removes](plugin-context.md#what-aide-removes)).

### How it ships its Service header

`sample::NotesService` is declared in [`include/sample/notesservice.hpp`](https://github.com/mrpilot2/aide/blob/main/demo/plugins/sample/include/sample/notesservice.hpp): an interface with pure virtual functions and its Service ID `org.aide.demo.sample.notes`, version 1, which starts with the Plugin ID. The header is a target of its own, separate from the Plugin:

```cmake
add_library(aide_demo_sample_services INTERFACE)
add_library(AideDemo::sample_services ALIAS aide_demo_sample_services)
target_sources(
  aide_demo_sample_services
  INTERFACE
    FILE_SET HEADERS BASE_DIRS include FILES include/sample/notesservice.hpp
)
target_link_libraries(aide_demo_sample_services INTERFACE Aide::AideCore)
```

Sample links it to implement the Service, Sample Companion to use it. Both are built in the same tree, so the target needs no package. A Plugin whose dependents are built elsewhere installs and exports such a target as a CMake package, see [Shipping your Service headers](dependencies.md#shipping-your-service-headers).

### Help

`"helpBaseUrl": "https://mrpilot2.github.io/aide/demo-help/plugins/sample"` gives Sample its own help site. The demo hosts it, as the section `plugins/sample/` of its help site ([`demo/help/docs/plugins/sample/`](https://github.com/mrpilot2/aide/tree/main/demo/help/docs/plugins/sample)), but for aIDE it could be anywhere: `org.aide.demo.sample/notes` opens on `…/plugins/sample/notes/`. The page `index.md` is the Plugin's `docsUrl`.

### Test

[`tests/sampleplugintest.cpp`](https://github.com/mrpilot2/aide/blob/main/demo/plugins/sample/tests/sampleplugintest.cpp) starts Sample in the [Plugin Test Host](testing.md), against a stand-in `demo::WorkspaceService` that records messages and project items. It checks that Sample runs, fails without the workspace, says hello, removes its project items when the host is destroyed, adds its settings page, Notification Group, Tool Window and Help Topics, and speaks German with a German `QLocale`.

---

## Sample Companion

### Descriptor

[`plugin.json`](https://github.com/mrpilot2/aide/blob/main/demo/plugins/sample-companion/plugin.json):

```json
"requiresRestart": true,
"dependencies": [
  { "id": "org.aide.demo.sample", "version": "1.0.0" },
  { "id": "org.aide.demo.sample-extras", "optional": true }
]
```

- **The dependency on Sample** lets it find `sample::NotesService`, and makes it run only while Sample 1.x runs. aIDE starts Sample first, and stops Sample Companion before it.
- **The Optional Dependency** names a Plugin ID that no Plugin has. Sample Companion runs without it; the settings page's detail pane lists it under **Depends on**, marked optional, with its state.
- **`requiresRestart`**: switching Sample Companion on or off marks it "restart required" instead of starting or stopping it.
- **No `helpBaseUrl`**, so its Help Topics open on the demo's help site.

### What it contributes

[`companionplugin.cpp`](https://github.com/mrpilot2/aide/blob/main/demo/plugins/sample-companion/src/companionplugin.cpp) finds `sample::NotesService` and `demo::WorkspaceService` and fails if one is missing. It adds a **Sample Companion** submenu with **Add Line to Sample Note**, which appends the line from its settings page to Sample's note, and **Show Sample Note in Log**, which shows the note through the workspace. It declares the Help Topics `org.aide.demo.sample-companion/overview` and `…/settings`. `stop()` forgets both Services.

### Help

Its pages are part of the demo's site, at [`demo/help/docs/org.aide.demo.sample-companion/`](https://github.com/mrpilot2/aide/tree/main/demo/help/docs/org.aide.demo.sample-companion): `overview.md` and `settings.md`, so `org.aide.demo.sample-companion/overview` opens on `https://mrpilot2.github.io/aide/demo-help/org.aide.demo.sample-companion/overview/`. The demo's [Help Coverage Test](../help/coverage-test.md) checks them with the demo's own topics.

### Test

[`tests/companionplugintest.cpp`](https://github.com/mrpilot2/aide/blob/main/demo/plugins/sample-companion/tests/companionplugintest.cpp) runs both Plugins in one host, `aide_add_plugin_test(… PLUGINS aide_demo_sample_plugin aide_demo_sample_companion_plugin)`, so Sample publishes the real `NotesService` that Sample Companion uses.
