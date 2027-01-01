# Demo Application Walkthrough

The [`demo/`](https://github.com/mrpilot2/aide/tree/main/demo) directory contains a fully working application that exercises every major aIDE feature. `main()` in `demo/src/main.cpp` is short; the configuration and setup live in `demo/src/demosetup.cpp`, so the demo's tests build the application exactly as `main()` does.

---

## main()

```cpp
int main(int argc, char* argv[])
{
    aide::Application::setOrganizationName("aide_company");
    aide::Application::setApplicationName("Fancy_Aide_Demo");
    aide::Application::setApplicationDisplayName("Fancy Aide Demo");

    // Declared before the Application and so destroyed after it: it holds
    // the demo's Services, which the Plugins use until they stop.
    std::unique_ptr<demo::DemoParts> demoParts;

    aide::Application app(argc, argv, demo::demoConfig());

    app.translator()->addAdditionalTranslationFilePath(
        QDir(":/demo_translations"), QString("demo"));

    demoParts = demo::setUpDemo(app);
    demo::startPlugins(app);

    return aide::Application::exec();
}
```

- The three static calls come before constructing `aide::Application`, because Qt derives the locations of the settings and the log file from them. See [Application Lifecycle](../fundamentals/application-lifecycle.md).
- `demo::demoConfig()` returns the [`ApplicationConfig`](../fundamentals/application-config.md).
- The translation files are registered before `setUpDemo()` creates any translated widgets. See [Translations](../ui/translations.md).
- `setUpDemo()` adds everything else, publishes the demo's Service, and returns the parts that must outlive the Plugins: the workspace behind that Service and the object that swaps the demo's icons when the Color Scheme changes (see [Reacting to appearance changes](../core/appearance.md#reacting-to-appearance-changes)).
- `startPlugins()` starts the demo's Plugins (see [Plugins](#plugins)).

---

## The configuration

`demo::demoConfig()`:

- enables `ShowLogInFileManagerAction` and `ReportBugAction`, which are off by default;
- sets a URL launcher that shows a preview of the bug report instead of opening a real issue, and passes all other URLs to the browser;
- sets the Help Base URL and declares the workspace's Help Topic (see [End-User Help](#end-user-help));
- registers the demo's Theme, Client Token and QSS (see [Appearance](#appearance));
- enables `Feature::ToolWindows` if this aIDE build has the Tool Windows component;
- enables `Feature::Plugins` if aIDE is shared (see [Plugins](#plugins)).

---

## Central widget

`buildCentralWidget()` sets a `QLabel` with translated text as the central widget. Without Tool Windows, it puts the label into a splitter together with aIDE's notification log view (`mainWindow()->notificationLogView()`), and `addNotificationLogToggle()` adds a checkable **Notification Log** action to the View menu. See [Main Window](../ui/main-window.md) and [Notifications](../core/notifications.md#notification-log-view).

---

## Tool Windows

With the component built in, `registerToolWindows()` registers a **Project** Tool Window with a fake file tree and enables aIDE's built-in Notifications and Log Tool Windows, each with a shortcut of the demo's choosing (Alt+1 to Alt+3):

```cpp
app.enableLogToolWindow(
    aide::BuiltInToolWindowOptions{}
        .setDefaultPlace(aide::ToolWindowAnchor::Bottom,
                         aide::ToolWindowSplit::Primary)
        .setInitiallyVisible(true)
        .setDefaultShortcut(QKeySequence(Qt::ALT | Qt::Key_3)));
```

See [Tool Windows](../ui/tool-windows.md).

---

## Registering settings pages

```cpp
app.settingsPageRegistry().addPage(std::make_unique<DemoSettingsPage>(
    aide::HierarchicalId("Demo Page 1")("Demo Subpage 1")("Demo Subpage 1.1"),
    aide::AideSettingsProvider::unversionableSettings()));
app.settingsPageRegistry().addPage(std::make_unique<DemoSettingsPage>(
    aide::HierarchicalId("Demo Page 1")("Demo Subpage 1")("Demo Subpage 1.2"),
    aide::AideSettingsProvider::unversionableSettings()));
```

Two settings pages are added under the same parent node (`Demo Page 1 > Demo Subpage 1`). Both use the `DemoSettingsPage` class but have different `HierarchicalId`s, so they appear as separate leaves in the settings tree.

`DemoSettingsPage` (in `demo/src/demosettingspage.hpp/.cpp`) demonstrates a full settings page implementation:

- It builds its UI from a `.ui` file (`demosettingspage.ui`).
- `isModified()` compares the state of the controls with the stored settings.
- `reset()` creates the widget if needed and reloads the stored values; `apply()` persists them.
- `groupTitles()` returns translated titles for the tree.
- `helpTopicId()` binds the page to the demo's `demo-settings` Help Topic.

See [Adding Settings Pages](../core/settings/adding-settings-pages.md).

---

## Extending the File menu

`extendFileMenu()` registers **New project ...**, so it appears in the Keymap, and adds it and a separator to the File menu before the Settings action:

```cpp
auto* actionNewProject =
    new QAction(QApplication::tr("New project ..."), mainWindow.get());

const auto newProjectId = CONSTANTS().MENU_FILE.addLevel("New");
actionRegistry->registerAction(actionNewProject, newProjectId);
actionRegistry->addActionToMenu(CONSTANTS().MENU_FILE, newProjectId,
                                CONSTANTS().FILE_SETTINGS);
actionRegistry->addSeparatorToMenu(CONSTANTS().MENU_FILE,
                                   CONSTANTS().FILE_SETTINGS);
```

See [Action Registry](../core/action-registry.md).

---

## The Demo menu

`buildDemoMenu()` creates a menu of its own with `createMenu()` and places it before Help. Its **Notifications** action opens a launcher dialog that triggers balloons, "Got it" tooltips, dialog banners and editor banners, using two notification groups registered at startup. See [Notifications](../core/notifications.md).

---

## Appearance

`demo::demoConfig()` registers the demo's appearance on the `ApplicationConfig`, so a persisted choice is applied once at startup:

- the **Demo Blue** Theme (Light Color Scheme, blue `window` / `alt-base` / `surface` tokens, its own `demo-blue` icon theme),
- the Client Token **`demo-accent`** with a Light and a Dark value, which Demo Blue overrides,
- a client QSS rule that styles the workspace description (`QLabel#demoDescription`) with `demo-accent` and aIDE's `text-muted`, `space-xs` and `space-md` tokens.

See [Themes and Styling](../core/themes.md) for the API. The `[Appearance]` tests in `ut.aide.demo.application` check the token per Theme and the resolved style sheet.

---

## Plugins

With a shared aIDE (the `*-shared-*` presets), the demo is a client application that takes Plugins. A static build leaves them out, with a CMake status message.

- **Plugin SDK:** [`demo/sdk/`](https://github.com/mrpilot2/aide/tree/main/demo/sdk) calls `aide_add_plugin_sdk()` with the application ID `org.aide.demo`. Its headers are the Service `demo::WorkspaceService` and `demo::demoMenuId()`, the ID of the Demo menu Plugins add to. The demo links it too (see [Plugin SDK](../plugins/plugin-sdk.md)).
- **Configuration:** `demoConfig()` turns on `Feature::Plugins`, adds the Install Location `plugins` next to the executable, passes `aidedemo::pluginSdkInfo()` to `setPluginSdk()`, and translates the Plugin Group "Samples" (see [Enabling Plugins](../plugins/enabling.md)).
- **Services:** `setUpDemo()` publishes the `DemoWorkspace` as `demo::WorkspaceService` before `startPlugins()`. Plugins post messages to the notification log through it, and add entries to the Project Tool Window, each returning an `aide::Registration` (see [Services](../plugins/services.md)).
- **Plugins:** two sample Plugins in [`demo/plugins/`](https://github.com/mrpilot2/aide/tree/main/demo/plugins), built into `plugins/` next to the demo's executable. **Sample** (`org.aide.demo.sample`) makes one of every kind of contribution, uses the demo's Service and publishes its own, and has its own help site in the section `plugins/sample/` of the demo help. **Sample Companion** (`org.aide.demo.sample-companion`) depends on Sample and uses its Service, has an Optional Dependency on a Plugin that doesn't exist, needs a restart, and has its help pages on the demo's site.

Open **Settings → Plugins** to enable and disable them. How they are written is in [Sample Plugins](../plugins/sample-plugins.md), and the author's side of Plugins in [Writing a Plugin](../plugins/writing-a-plugin.md).

---

## End-User Help

`demo::demoConfig()` (in `demo/src/demosetup.cpp`) points help at the demo's
own End-User Help site, published to `https://mrpilot2.github.io/aide/demo-help/`.
The demo has three Help Topics of its own:

- `demo-settings`, returned by `DemoSettingsPage::helpTopicId()`, opened by
  the Settings dialog's **Help** button;
- `demo-workspace`, bound to the central widget with `aide::setHelpTopic()`
  and declared with `ApplicationConfig::declareHelpTopic()`, opened by
  Context Help anywhere in the workspace;
- `demo-project`, set on the Project Tool Window's descriptor with
  `setHelpTopic()` (only with Tool Windows).

The site lives in `demo/help/`: an index page, a page per demo topic, and
`pymdownx.snippets` stubs that include aIDE's own pages for `appearance`,
`keymap`, `notifications`, `plugins`, `tool-windows`, `notifications-tool-window` and
`log-tool-window`, and the pages of the [sample Plugins](#plugins)
(the recipe is described in
[Building the Help Site](../help/help-site.md)). Build it from the repository
root with:

```bash
python3 -m venv build/help-venv
build/help-venv/bin/pip install -r demo/help/requirements.txt
AIDE_HELP_DIR="$PWD/aide/help" build/help-venv/bin/mkdocs build --strict \
  -f demo/help/mkdocs.yml -d "$PWD/build/demo-help-site"
```

The `ut.aide.demo.application` test builds the demo through `demoConfig()` and
`setUpDemo()`, like `main()`, and checks that every ID in
`declaredHelpTopics()` has a `<id>/index.html` in the site directory given by
`AIDE_DEMO_HELP_SITE_DIR`. Without that variable the check is skipped (see
[Help Coverage Test](../help/coverage-test.md)):

```bash
AIDE_DEMO_HELP_SITE_DIR="$PWD/build/demo-help-site" \
  ./build/client-unix-static-debug/bin/ut.aide.demo.application
```
