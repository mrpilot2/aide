# Translations and Help

For Plugin authors: how a Plugin speaks the application's language and opens its own End-User Help.

---

## Translations

A Plugin ships its own translations in its library. Mark its texts with `tr()` as usual; a Plugin class that isn't a `QObject` gets `tr()` from `Q_DECLARE_TR_FUNCTIONS(<class>)`. Pass its Qt Linguist files as `TS_FILES`, each named after the Plugin ID and a language, else the configuration stops with an error:

```cmake
aide_add_plugin(
  myplugin
  # ... as in Writing a Plugin
  TS_FILES
    translations/com.acme.myplugin_de.ts
    translations/com.acme.myplugin_fr_FR.ts
)
```

- They are compiled under `:/aide/plugins/<Plugin ID>/translations/` through `qt_add_translations()`, which needs Qt's LinguistTools and creates its usual lupdate target to update the files from your sources.
- aIDE installs the translations for the application's language after it constructs the Plugin object, before `start()`, and removes them once the object is destroyed after `stop()` or a failed `start()`. So texts from the constructor aren't translated, and the destructor may still translate.
- The language follows the application's: if the Plugin lacks it, its texts stay English, without a message. The Plugin's languages aren't offered as languages of the application.
- Translate texts under your own classes' contexts only: your translations are installed for the whole application while the Plugin runs (see [Limits](limits.md#translating-under-another-classs-context)).

The name and description on the Plugins settings page come from `plugin.json`, not from `.ts` files: add `"name[de]"`, `"description[de]"` and so on there (see [Plugin Descriptor](writing-a-plugin.md#plugin-descriptor)). The names of Plugin Groups are translated by the application.

---

## Help Topics

A Plugin's widgets, settings pages and Tool Windows use [Help Topics](../help/index.md) like the application's: Context Help and the Settings dialog's Help button open the topic's Help Page in the browser. A Plugin's Help Topic IDs start with its Plugin ID and `/`. The topics of its settings pages and Tool Windows are collected automatically; a topic set on a widget with `aide::setHelpTopic()` must be declared in `start()`, so the application's and the Plugin's tests can check that every one has a page:

```cpp
const aide::HelpTopicId importTopic{"com.acme.charts/import"};

aide::PluginStartResult ChartsPlugin::start(aide::PluginContext& context)
{
    context.declareHelpTopic(importTopic);          // needed for widgets; false for other IDs
    aide::setHelpTopic(m_importPanel, importTopic); // Context Help on a widget
    context.toolWindows().registerToolWindow(
        aide::ToolWindowDescriptor{context.makeId("charts"), tr("Charts")}
            .setHelpTopic(aide::HelpTopicId{"com.acme.charts/charts"}),
        [] { return new ChartsView; });
    // A settings page returns its topic from helpTopicId().
    return aide::PluginStartResult::success();
}
```

The declarations are removed when the Plugin stops. How to bind topics is in [Binding topics](../help/index.md#binding-topics).

### Where the pages live

Where a topic opens depends on whether the Plugin has its own help site. Ask the application's documentation which it wants:

| `plugin.json` | The topic `com.acme.charts/import` opens on | Who publishes the page |
|---------------|---------------------------------------------|------------------------|
| `"helpBaseUrl": "https://help.acme.example/charts"` | `https://help.acme.example/charts/import/` | You, on your own help site |
| No `helpBaseUrl` | `<application's Help Base URL>/com.acme.charts/import/` | The application, on its help site |

- The application's remaps apply first: it can move a Plugin's topic onto its own site, or disable it (see [Plugin Help Topics](../help/index.md#plugin-help-topics)).
- `<helpBaseUrl>/<rest>/` is an mkdocs directory URL: with an mkdocs site at `helpBaseUrl`, the page `docs/import.md` is served at `import/`, and nested topics such as `com.acme.charts/settings/colors` at `settings/colors/`. [Building the Help Site](../help/help-site.md) shows such a site.
- Without `helpBaseUrl`, give the application's help authors a page per topic, at `<Plugin ID>/<rest>.md` of their site.
- `docsUrl` is a separate link on the Plugins settings page's detail pane, for example to your site's index.

### Checking every topic has a page

The [Plugin Test Host](testing.md#checking-help-topics) lists the topics that open on your own help site with `declaredHelpTopics(PluginId)`, so a test can check each `<helpBaseUrl>/<rest>/` against your built site. Topics that open on the application's site are in `Application::declaredHelpTopics()`, which the application's [Help Coverage Test](../help/coverage-test.md) checks.

The demo has one of each: Sample has its own help site, at the section `plugins/sample/` of the demo help, and Sample Companion's pages are on the demo's site under `org.aide.demo.sample-companion/` (see [Sample Plugins](sample-plugins.md)).
