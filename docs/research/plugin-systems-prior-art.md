# Prior art: plugins in Qt Creator and the IntelliJ Platform

Research for [issue #291](https://github.com/mrpilot2/aide/issues/291), part of the [plugin system map](https://github.com/mrpilot2/aide/issues/290). It records facts and trade-offs; the decisions belong to the tickets it blocks.

**Sources.** Qt Creator: the [Extending Qt Creator Manual](https://doc.qt.io/qtcreator-extending/plugin-meta-data.html) (21.0.0) and source at tag v21.0.1. IntelliJ: the [Plugin SDK docs](https://plugins.jetbrains.com/docs/intellij/plugin-configuration-file.html) and `intellij-community` branch 263 at `0d1cd725`. All read in December 2026. Statements marked *Inference* are our reading, not something a source says. Nothing was run: behaviour is taken from docs and code.

**Licence.** ExtensionSystem is [commercial or GPL-3.0 with exception](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/iplugin.h#L1-L2); the IntelliJ code cited here is [Apache 2.0](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/platform-impl/src/com/intellij/ide/plugins/AwaitClassloaderUnloadStrategy.kt#L1). aIDE is MIT, so Qt Creator's code is a reference to learn from, not one to copy.

## What matters for aIDE

1. **Qt Creator is the closer technical match** (C++/Qt libraries loaded in-process by `QPluginLoader`). **It never disables a plugin at runtime.** Its `SoftLoadable` flag covers enabling only; disabling always asks for a restart. aIDE's "immediately when the plugin supports it" promise goes further than its nearest relative.
2. **IntelliJ does disable at runtime, because contributions are declared rather than made in code.** The host knows which plugin owns each contribution, so it can check beforehand whether unloading is possible, and remove everything itself.
3. **IntelliJ's hardest step does not apply to aIDE.** It must get the plugin's class loader garbage-collected. The map already lets a library stay in memory until exit, so aIDE only has to withdraw contributions and destroy objects.
4. **Descriptor readable without running plugin code.** Both do this. In Qt it is `Q_PLUGIN_METADATA` JSON read through `QPluginLoader::metaData()`.
5. **Qt's own check is looser than the map's rule.** Qt accepts a plugin built against an older minor version of the same major. "Exact Qt version" and "exact aIDE version" need aIDE's own check.
6. **Only Qt Creator's crash recovery covers native crashes, as far as we found.** It writes the plugin's ID to a lock file around each load step and asks about it on the next start. IntelliJ's recovery, in the code we read, relies on catching exceptions.
7. **Disabling a plugin that others need asks first.** Both plugin pages list the affected plugins before changing anything.
8. **Qt Creator forgets the choice for a missing plugin.** It rewrites its lists from the plugins it found, which conflicts with the map's "always kept" rule.

## 1. Plugin descriptor

| | Qt Creator | IntelliJ |
|---|---|---|
| Format | JSON | XML |
| Location | [Compiled into the library as Qt plugin meta data](https://doc.qt.io/qtcreator-extending/plugin-meta-data.html) | [META-INF/plugin.xml in the plugin JAR](https://plugins.jetbrains.com/docs/intellij/plugin-content.html) |
| Required | `Id`, `Version`, `VendorId` (see below) | [name, version, vendor, description, idea-version](https://plugins.jetbrains.com/docs/intellij/plugin-configuration-file.html); `id` falls back to `name` |
| Host compatibility | Dependency on the `core` plugin's version | `idea-version`: `since-build`, optional `until-build` |
| Contributions | Not listed; made in code | Listed: extensions, services, actions, listeners |

**Qt Creator fields.** The docs call only `Id` and `Version` [mandatory](https://doc.qt.io/qtcreator-extending/plugin-meta-data.html), but the parser also [rejects a descriptor without VendorId](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginspec.cpp#L1064-L1065). `Id` [must be lowercase](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginspec.cpp#L1017-L1021). Optional: `Name`, `Vendor`, `CompatVersion`, `Category`, `Copyright`, `License`, `Description`, `LongDescription`, `Url`, `DocumentationUrl`, `Platform` (a regular expression), `Dependencies`, `Recommends`, `Arguments`, and the flags `Experimental`, `Deprecated`, `DisabledByDefault`, `SoftLoadable` and `Required` ([full table](https://doc.qt.io/qtcreator-extending/plugin-meta-data.html)).

This covers every field the map asks for: ID, name, version, vendor, group (`Category`), project URL, docs URL, copyright and license.

**IntelliJ fields.** There is no copyright, license or docs URL element on the [descriptor page](https://plugins.jetbrains.com/docs/intellij/plugin-configuration-file.html); it has a plugin `url`, vendor URL and email, and `change-notes`. A `category` is [read by the code](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/core-impl/src/com/intellij/ide/plugins/PluginMainDescriptor.kt#L129-L136) but absent from that page, which says undocumented items are for JetBrains only.

**Who decides "required".** In Qt Creator the plugin declares `Required` itself, and it is [only used for the Core plugin](https://doc.qt.io/qtcreator-extending/plugin-meta-data.html). In IntelliJ the product decides: [essential plugins, and whatever they need, cannot be disabled](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/core-impl/src/com/intellij/ide/plugins/PluginManagerCore.kt#L551-L585). IntelliJ's model matches the map's "the client, never the plugin".

**Generating it.** Qt Creator's CMake helper [fills in the version and dependency list from the linked targets](https://github.com/qt-creator/qt-creator/blob/v21.0.1/cmake/QtCreatorAPI.cmake#L951-L1013), so descriptor and linkage cannot drift apart.

**Trade-off.** Embedded JSON is one file to install and cannot be separated from its library, but changing it means rebuilding. Qt documents reading it as [fast and inexpensive, without loading the plugin](https://doc.qt.io/qt-6/qpluginloader.html#metaData).

## 2. Lifecycle

**Qt Creator** has explicit phases ([Plugin Life Cycle](https://doc.qt.io/qtcreator-extending/plugin-lifecycle.html)). "Load queue" order means dependencies first.

| Step | Order | What happens |
|---|---|---|
| Read, Resolve | | Read meta data, match dependencies |
| Load | Dependencies first | Library loaded, `IPlugin` constructed |
| `initialize()` | Dependencies first | Publish own interfaces; those of dependencies are ready |
| `extensionsInitialized()` | Dependents first | Dependents have registered; finish anything they extend |
| `delayedInitialize()` | Dependents first, after the UI is up | Non-critical work |
| `aboutToShutdown()` | Dependencies first | Disconnect; may request asynchronous shutdown |
| Destructor | Dependents first | Free everything |

- Each phase completes for all plugins before the next one starts ([loadPlugins](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginmanager.cpp#L1278-L1323)).
- `initialize()` returns a [Result carrying an error message](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/iplugin.h#L33).
- Asynchronous shutdown is [cut off after 10 seconds](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginmanager.cpp#L1379-L1400).
- Ties are broken by [sorting plugins by ID](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginmanager.cpp#L1872-L1873), so the order is reproducible.

**IntelliJ** has no per-plugin entry point in current practice. [Components](https://plugins.jetbrains.com/docs/intellij/plugin-components.html), the old mechanism, are deprecated and block dynamic loading. Services are [created on first use](https://plugins.jetbrains.com/docs/intellij/plugin-services.html), and listeners [on the first event](https://plugins.jetbrains.com/docs/intellij/plugin-listeners.html). Running code at application start is [discouraged](https://plugins.jetbrains.com/docs/intellij/plugin-components.html). For cleanup, a service implements `Disposable`, which is [disposed on exit or plugin unload](https://plugins.jetbrains.com/docs/intellij/disposers.html).

**Trade-off.** Qt Creator's model is simple and familiar to C++ authors, but every enabled plugin costs startup time and the host cannot see what a plugin did. IntelliJ's is lazy and inspectable, but relies on creating classes by name, which C++ lacks: aIDE would need factories registered in code.

## 3. Enabling and disabling

### Qt Creator

- **Enable** is immediate only if the plugin and [all its dependencies are soft-loadable or already running](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginspec.cpp#L514-L527). It then [runs all the phases for the new plugins](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginmanager.cpp#L1326-L1373).
- **Disable** [always sets "restart required"](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/plugins/coreplugin/plugindialog.cpp#L82-L92); the newer Extensions page [does the same](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/plugins/extensionmanager/extensionmanagerwidget.cpp#L423-L438). The plugin manager has no function to stop or unload a single plugin.
- A plugin qualifies if it [only hooks into functionality that supports updating during runtime](https://doc.qt.io/qtcreator-extending/plugin-meta-data.html). This is the author's promise; nothing checks it.

**Stored state.** Only differences from the default are saved: `Plugins/Ignored` and `Plugins/ForceEnabled`. The lists are [rebuilt from the plugins currently found](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginmanager.cpp#L891-L905), so the choice for an absent plugin is lost at the next save. Install-wide settings can [override the defaults](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginmanager.cpp#L915-L924).

### IntelliJ

Without a restart if [all restrictions are met](https://plugins.jetbrains.com/docs/intellij/dynamic-plugins.html): no components, every action group has an ID, all extension points used are marked `dynamic`, no service overrides, and no `require-restart="true"`. The docs name native libraries as a reason to set that flag.

- The host [verifies this itself](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/platform-impl/src/com/intellij/ide/plugins/DynamicPluginsValidators.kt#L45-L80) before changing anything, and records a reason when it cannot.
- Other plugins can [veto](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/platform-impl/src/com/intellij/ide/plugins/DynamicPluginsValidators.kt#L128-L157) loading or unloading.
- Once a restart is pending, [further dynamic changes are refused](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/platform-impl/src/com/intellij/ide/plugins/DynamicPluginsValidators.kt#L114-L117).
- The choice is [saved first, then applied](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/platform-impl/src/com/intellij/ide/plugins/DynamicPluginEnabler.kt#L92-L109). If the runtime change fails, it still takes effect on restart.
- State lives in [disabled_plugins.txt](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/core-impl/src/com/intellij/ide/plugins/DisabledPluginsState.kt#L28-L42), a list of IDs. It is [edited by adding and removing IDs](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/core-impl/src/com/intellij/ide/plugins/DisabledPluginsState.kt#L143-L152), so IDs of missing plugins survive.

**Trade-off.** A self-declared flag is cheap but can be wrong. A host check is reliable, but only works if the host can see all contributions.

## 4. Dependencies

| | Qt Creator | IntelliJ |
|---|---|---|
| Version rule | `CompatVersion <= wanted <= Version` ([docs](https://doc.qt.io/qtcreator-extending/plugin-meta-data.html)) | [None: no minimum or maximum for non-bundled plugins](https://plugins.jetbrains.com/docs/intellij/plugin-dependencies.html) |
| Who states the range | The provider, through `CompatVersion` | |
| Kinds | `required`, `optional`, `test` | Required or optional, plus `incompatible-with` |
| Cycles | [Error naming the chain](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginmanager.cpp#L1426-L1439) | [Plugins in the cycle fail to load](https://plugins.jetbrains.com/docs/intellij/plugin-configuration-file.html) |

**Optional dependencies.** Qt Creator loads the dependency first if present, but the plugin [is not told and may not link against it](https://doc.qt.io/qtcreator-extending/plugin-meta-data.html); it looks objects up by name and calls them through `QMetaObject`. IntelliJ puts the optional part in [a second descriptor file](https://plugins.jetbrains.com/docs/intellij/plugin-dependencies.html), loaded only when the dependency is available.

**Disabling a plugin others need.**

- Both ask first. Qt Creator: ["Disabling X will also disable the following plugins"](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginmanager.cpp#L1630-L1648). IntelliJ: ["Disable Dependent Plugins"](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/platform-impl/src/com/intellij/ide/plugins/newui/MyPluginModel.kt#L959-L1004). Enabling asks the same about required plugins.
- Qt Creator also has a fallback: a disabled plugin that an enabled one requires is [enabled indirectly](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginspec.cpp#L476-L485), and the list says so in a [tooltip](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginview.cpp#L119-L121). "Disabled" is therefore not absolute.
- IntelliJ does not load the dependent and reports ["Requires plugin X to be enabled"](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/core-api/resources/messages/CoreBundle.properties#L34-L35). It names [the disabled root, not an intermediate plugin](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/platform-impl/spec/plugin-manager/plugin-loading-problems.spec.md#L72-L74).

**Docs and code disagree.** The Qt Creator docs say a dependency's version [can be empty](https://doc.qt.io/qtcreator-extending/plugin-meta-data.html), but the parser [validates it](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginspec.cpp#L1147-L1158) against a [pattern that needs at least one digit](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginspec.cpp#L1243-L1246), so an empty version is an error.

**Host version check.** Qt Creator plugins are [binary compatible only within a minor release](https://github.com/qt-creator/qt-creator/blob/v21.0.1/doc/qtcreatordev/src/coding-style.qdoc#L65-L87). User plugins are searched in [per-version directories](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/app/main.cpp#L570-L598), so an upgraded application does not see plugins built for the old one. An environment variable [switches version checks off for development](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginspec.cpp#L649-L661).

**Qt version check.** Qt refuses a plugin with a [different major or newer minor version](https://github.com/qt/qtbase/blob/v6.11.0/src/corelib/plugin/qlibrary.cpp#L784-L801), and mixed debug/release builds where the platform requires a match. Older minor versions are accepted.

## 5. Sharing objects

**Qt Creator: object pool.** A global list of `QObject`s in the plugin manager ([docs](https://doc.qt.io/qtcreator-extending/pluginmanager.html)).

- Lookup is by type, name or predicate. With several matches, [one is chosen arbitrarily](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginmanager.cpp#L210-L220).
- `objectAdded` and `aboutToRemoveObject` signals report changes.
- The pool [does not own objects](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginmanager.cpp#L283-L295): whoever added one must remove and delete it.
- It does not record which plugin added an object.
- [Invoker](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginmanager.cpp#L141-L207) calls methods by name without a shared header; argument types must match exactly.

Plugins that link to each other also use exported classes directly. The Core plugin, for example, [sets up ActionManager for others in initialize()](https://doc.qt.io/qtcreator-extending/plugin-lifecycle.html).

**IntelliJ: two mechanisms.**

- **Service**: one instance per scope, created on demand, with an [optional interface separate from the implementation](https://plugins.jetbrains.com/docs/intellij/plugin-services.html). For "I need X".
- **Extension point**: a named, typed slot that [other plugins fill](https://plugins.jetbrains.com/docs/intellij/plugin-extension-points.html) with code or data. For "anyone may add an X". To be dynamic, the owner must [list extensions on every use and store none, or listen for changes](https://plugins.jetbrains.com/docs/intellij/plugin-extension-points.html).

**Visibility.** An IntelliJ plugin only sees classes of plugins it [declares as dependencies](https://plugins.jetbrains.com/docs/intellij/plugin-class-loaders.html). Qt Creator's pool is open to all.

**Trade-off.** The pool is one small mechanism for both needs, but has no contract, no owner and no uniqueness rule. IntelliJ's split is clearer but larger. *Inference:* the map's Services match IntelliJ services; the "anyone may add" case is what aIDE's own registries (actions, settings pages, Tool Windows) already do.

## 6. Cleaning up contributions

**Qt Creator** leaves it to the plugin: destructors [should free memory and other resources](https://doc.qt.io/qtcreator-extending/plugin-lifecycle.html). This runs only at exit or [after a failed start](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginmanager.cpp#L1305-L1313). Objects left in the pool are [logged at shutdown](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginmanager.cpp#L1396-L1400). If `initialize()` registered something and then failed, only the plugin's destructor can undo it.

**IntelliJ** has the host do it. [Unloading a plugin](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/platform-impl/src/com/intellij/ide/plugins/DynamicPluginsSupportImpl.kt#L568-L633) works in this order:

1. [Announce the unload](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/platform-impl/src/com/intellij/ide/plugins/DynamicPluginsSupportImpl.kt#L258-L268) and [cancel background work](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/platform-impl/src/com/intellij/ide/plugins/DynamicPluginsSupportImpl.kt#L541-L566). Work that takes over 10 seconds is logged, and still waited for.
2. Remove actions.
3. Remove extensions, then extension points.
4. Dispose services and drop listeners.
5. Dispose remaining objects whose class came from the plugin.
6. [Clear caches](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/platform-impl/src/com/intellij/ide/plugins/DynamicPluginsSupportImpl.kt#L280-L282), then wait for the class loader to be collected.

Dependents [go first](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/platform-impl/src/com/intellij/ide/plugins/DynamicPluginsSupportImpl.kt#L413-L434), and all settings and documents are [saved before anything is removed](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/platform-impl/src/com/intellij/ide/plugins/DynamicPluginsSupportImpl.kt#L121).

If something still holds on to the plugin, the user gets [a warning with a restart button](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/platform-impl/src/com/intellij/ide/plugins/AwaitClassloaderUnloadStrategy.kt): "plugin didn't unload fully, this may cause functionality issues".

**The main trap.** Registering a resource with the application instead of a plugin-owned parent means it [outlives the plugin](https://plugins.jetbrains.com/docs/intellij/disposers.html). JetBrains added a code inspection for it.

**For aIDE.** C++ has no class loader to identify an object's plugin, so ownership has to be recorded at registration, for example through a per-plugin handle or parent object. *Inference:* a missed contribution is worse here than in Java. If the library stays loaded, code pointers remain valid, but a leftover action or factory can still use the plugin's destroyed objects.

## 7. Failure handling

### Load errors

- **Qt Creator** stores an error per plugin and carries on. Dependents get ["dependency failed to load", with the reason](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginmanager.cpp#L1773-L1786). Exceptions from `initialize()` are [caught and recorded](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginspec.cpp#L1424-L1436); those from `extensionsInitialized()` [are not](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginspec.cpp#L1462-L1463). Errors of enabled plugins appear [once the main window is shown](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/plugins/coreplugin/icore.cpp#L1452-L1459), in [one dialog](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginerroroverview.cpp#L81-L97).
- **Not a plugin**: libraries without the right IID are [ignored](https://doc.qt.io/qtcreator-extending/plugin-lifecycle.html), with [an info-level log entry](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginmanager.cpp#L2009-L2019).
- **Same ID twice**: Qt Creator [fails both](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginmanager.cpp#L958-L973); IntelliJ [picks the newest compatible version](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/core-impl/src/com/intellij/ide/plugins/pluginInitContextSelectCandidateSubset.kt#L9-L16).
- **IntelliJ** has [a short and a long message per cause](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/core-api/resources/messages/CoreBundle.properties#L29-L82), and its startup notification offers [to enable the missing dependencies or disable the failing plugins](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/platform-impl/src/com/intellij/ide/plugins/DefaultPluginLoadingProblemsNotificationHandler.kt#L19-L41).

### Crash at startup

- **Qt Creator** writes a [lock file with the plugin ID](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginmanager.cpp#L1468-L1516) around [each load step](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginmanager.cpp#L1749-L1751) and removes it afterwards. If the file exists on the next start, it [offers to disable the plugin temporarily](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginmanager.cpp#L1518-L1555), along with its dependents. Making it permanent is left to the user. Required plugins are skipped.
  - `delayedInitialize()` [runs outside the lock](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginmanager.cpp#L843-L860), so crashes there or later are not attributed.
  - *Inference:* the file is per settings directory and installation path, so a second instance started while the first is loading could see it and blame the wrong plugin.
- **IntelliJ** catches a startup exception, finds the plugin, [disables it permanently, shows the error and exits](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/platform-impl/src/com/intellij/platform/ide/bootstrap/StartupErrorReporter.java#L399-L411). The user restarts. Essential plugins are [never disabled this way](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/platform-impl/src/com/intellij/platform/ide/bootstrap/StartupErrorReporter.java#L418-L437). We found no equivalent of the lock file, but did not search the whole code base (*unverified*).
- **Errors later on**: IntelliJ's error dialog [names the plugin and offers to disable it](https://plugins.jetbrains.com/docs/intellij/ide-infrastructure.html).

### Safe mode

| | Qt Creator | IntelliJ |
|---|---|---|
| No optional plugins | [-noload all](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/optionsparser.cpp#L160-L183) | [disableNonBundledPlugins](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/core-api/src/com/intellij/idea/ApplicationStartArguments.kt#L9) |
| One plugin | `-noload <id>`, `-load <id>` | [idea.load.plugins.id](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/core-impl/src/com/intellij/ide/plugins/ProductPluginInitContext.kt#L87-L96) loads only those listed |
| Skip crash check | [-no-crashcheck](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/optionsparser.cpp#L219-L225) | |

All apply to one run and leave the saved choice alone. Qt Creator's `-noload all` also [covers Core](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/optionsparser.cpp#L165-L168), after which it [refuses to start](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/app/main.cpp#L982-L986) unless something enables Core again.

## 8. Plugin manager UI

**Qt Creator, Installed Plugins dialog**

- Tree grouped by `Category`, with ["Utilities" for plugins without one](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginview.cpp#L361-L369). Columns: [Name, Load, Version, Vendor](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginview.cpp#L280).
- Each group has [a three-state checkbox](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginview.cpp#L224-L238) that skips required plugins when changed.
- An icon shows [running, error or not loaded](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginview.cpp#L130-L135). Names carry ["deprecated" or "experimental"](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginview.cpp#L102-L111).
- Required plugins are [checked and locked, with the tooltip "Plugin is required."](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/pluginview.cpp#L146-L150).
- A [details view](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/libs/extensionsystem/plugindetailsview.cpp#L61-L82) shows every descriptor field, the file location, and "Loadable without restart".
- Changes apply on OK, followed by [one restart question](https://github.com/qt-creator/qt-creator/blob/v21.0.1/src/plugins/coreplugin/plugindialog.cpp#L104-L113): "Plugin changes will take effect after restart."
- A separate Extensions page adds a remote catalogue, out of scope for aIDE.

**IntelliJ, Plugins settings page**

- Two main groups: Installed and Bundled ([user docs](https://www.jetbrains.com/help/idea/managing-plugins.html)). Bundled plugins are [grouped by category, with "Other" for the rest](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/platform-impl/spec/plugin-manager/unified-plugin-manager-ui.spec.md#L919-L920). Categories have [Enable all / Disable all](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/platform-impl/src/com/intellij/ide/plugins/InstalledPluginsTab.kt#L690-L723).
- Plugins [with errors come first, then enabled before disabled](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/platform-impl/spec/plugin-manager/unified-plugin-manager-ui.spec.md#L358-L360).
- Errors appear [in the row and in the details, with an Enable link when a disabled dependency is the cause](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/platform-impl/spec/plugin-manager/plugin-loading-problems.spec.md#L230-L236). A plugin the user disabled [shows no error](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/platform-impl/spec/plugin-manager/plugin-loading-problems.spec.md#L174).
- Changes are collected and [committed by Apply or OK](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/platform-impl/spec/plugin-manager/plugin-operations.spec.md#L134). A pending restart shows as [one button in the page header](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/platform-impl/spec/plugin-manager/plugin-operations.spec.md#L420).
- Third-party plugins get [a consent dialog when new ones appear](https://github.com/JetBrains/intellij-community/blob/0d1cd7259442e8d91d91aaa57ddc9ec267d39e30/platform/core-impl/src/com/intellij/ide/plugins/ProductPluginInitContext.kt#L183-L200).

**Common ground.** Search field, grouping by category, locked required plugins, errors next to the plugin, a question before touching other plugins, and one restart prompt per batch rather than per toggle.

## Not verified

- Runtime behaviour: neither application was run, including the empty-version and two-instance cases above.
- Whether IntelliJ handles a native crash at startup in code outside the files read.
- Branch 263 contains both an older and a newer "unified" Plugins page. We did not check which one ships by default.
