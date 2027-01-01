# Testing

For Plugin authors, and for client developers testing their Required Plugins: how to start real Plugins in automated tests, against stand-ins for the application's Services.

---

## The Plugin Test Host

The Plugin Test Host is the class `aide::PluginTestHost` (`aide/plugintesthost.hpp`) in the library `Aide::AidePluginTesting`, which comes with every Plugin SDK package and doesn't depend on a test framework. It builds a minimal `Application` with `Feature::Plugins` on, loads the Plugins under test the way the real application does, and lets the test check their Plugin States and contributions. There is no fake Plugin Context: the Plugin runs against the real aIDE, so what passes here works in the application, as far as the stand-ins behave like the real Services.

---

## Setting up a test with `aide_add_plugin_test()`

```cmake
aide_add_plugin_test(<test> PLUGINS <plugin target>...)
```

```cmake
find_package(Catch2 3 REQUIRED)

add_executable(myplugin_test tests/myplugin_test.cpp)
aide_add_plugin_test(myplugin_test PLUGINS myplugin)
target_link_libraries(myplugin_test PRIVATE Catch2::Catch2WithMain)

enable_testing()
add_test(NAME myplugin_test COMMAND myplugin_test)
```

`<test>` is an executable target, and `PLUGINS` are Plugins created with `aide_add_plugin()` in the same project. `aide_add_plugin_test()`:

- links `Aide::AidePluginTesting` and the Plugins' Plugin SDKs, so the test includes the application's Service headers;
- builds the Plugins before the test;
- defines `aide::pluginsUnderTest()` in the test: the folders `aide_add_plugin()` wrote the Plugins to.

It doesn't register a test with CTest, so use any test framework and register the test as it does, such as `add_test()` or `catch_discover_tests()`.

---

## Writing a test

A test creates the host with the Plugins under test and the application's Plugin SDK info, publishes stand-ins for the Services, starts the Plugins and checks the result:

```cpp
#include <catch2/catch_test_macros.hpp>

#include <MyApplicationPluginSdk/pluginsdkinfo.hpp>
#include <aide/application.hpp>
#include <aide/plugintesthost.hpp>
#include <aide/servicepublisherinterface.hpp>
#include <demo/workspaceservice.hpp>

namespace
{
    // What the application's workspace would do, recorded for the checks.
    class StandInWorkspace : public demo::WorkspaceService
    {
    public:
        void showMessage(const QString& text) override { messages << text; }

        aide::Registration registerProjectItem(const QString& name) override
        {
            projectItems << name;
            return aide::Registration{[this, name] { projectItems.removeOne(name); }};
        }

        QStringList messages;
        QStringList projectItems;
    };
} // namespace

TEST_CASE("My Plugin greets the workspace")
{
    StandInWorkspace workspace; // outlives the host, which stops the Plugins
    aide::PluginTestHost host{aide::pluginsUnderTest(), myapplication::pluginSdkInfo()};
    host.services().publish<demo::WorkspaceService>(workspace);

    const auto missing = host.startPlugins(); // the Required Plugins that aren't running
    REQUIRE(missing.empty());

    REQUIRE(host.pluginState(aide::PluginId{"com.acme.myplugin"}) == aide::PluginState::Running);
    REQUIRE(workspace.messages == QStringList{"My Plugin is running"});
}
```

| Function | Does |
|----------|------|
| `PluginTestHost(folders, sdk, config = {})` | Builds the `Application`. `folders` are the Plugin folders, `aide::pluginsUnderTest()`; `sdk` the application's `pluginSdkInfo()`; `config` your rules, see [Configuring the host](#configuring-the-host) |
| `services()` | Where the test publishes its stand-ins, before `startPlugins()`. They must outlive the host |
| `startPlugins()` | Starts the Plugins, once; returns the Required Plugins that aren't running |
| `plugins()`, `plugin(id)`, `pluginState(id)` | The Plugins under test with their [Plugin States](index.md#plugin-states) and reasons |
| `declaredHelpTopics(id)` | The Help Topics of the running Plugin `id` that open on its own help site |
| `application()` | The `Application`, whose registries hold the contributions |
| `installLocation()` | The temporary Install Location with the copies of the Plugins |

Destroying the host stops the Plugins and destroys the `Application`; create the stand-ins before the host, so they are destroyed after it.

---

## Service stand-ins

A stand-in implements the application's Service interface, as in the example above, and records what the Plugin did or returns what the test wants. Some things to test with them:

- **The happy path.** Trigger the Plugin's actions and check the calls on the stand-in.
- **A missing Service.** Publish nothing, and check the Plugin fails with a reason instead of crashing:

  ```cpp
  aide::PluginTestHost host{aide::pluginsUnderTest(), myapplication::pluginSdkInfo()};
  std::ignore = host.startPlugins();
  REQUIRE(host.pluginState(aide::PluginId{"com.acme.myplugin"}) == aide::PluginState::Failed);
  REQUIRE_FALSE(host.plugin(aide::PluginId{"com.acme.myplugin"})->reason.isEmpty());
  ```

- **Registrations.** Destroy the host, with `std::unique_ptr<PluginTestHost>` and `reset()`, and check that what the Plugin registered with a registry Service is gone again.

The application's documentation says what its Services do; a client can ship stand-ins for them in its Plugin SDK to spare every author writing their own.

### Plugins that depend on other Plugins

A Plugin that uses another Plugin's Service needs that Plugin under test too, so the dependency starts first and publishes its Service. List both in `PLUGINS`, if both are targets of your project:

```cmake
aide_add_plugin_test(report_test PLUGINS charts report)
```

A required dependency can't be replaced by a stand-in: without the Plugin itself, the dependency is missing and your Plugin doesn't start. Test with the real provider Plugin, built or installed next to yours. A stand-in works for an Optional Dependency's Service, if your `plugin.json` declares it optional anyway.

---

## Checking contributions

The contributions are in the registries of `host.application()`, as in the application: `actionRegistry()`, `settingsPageRegistry()`, `toolWindowManager()`, `notificationManager()`, `appearanceManager()`, `closeCheckRegistry()` and `declaredHelpTopics()`.

```cpp
auto& app = host.application();

auto action = app.actionRegistry()->action(aide::HierarchicalId("com.acme.myplugin")("open"));
REQUIRE(action.has_value());
(*action)->trigger();

REQUIRE(app.notificationManager()
            .group(aide::HierarchicalId("com.acme.myplugin")("notifications"))
            .has_value());
```

### Checking Help Topics

`declaredHelpTopics(PluginId)` lists the Help Topics that open on the Plugin's own help site (those with `helpBaseUrl`), as full IDs `<Plugin ID>/<rest>`. Build your help site first, pass its folder to the test, and check each `<rest>/index.html` exists:

```cpp
const QDir site{qEnvironmentVariable("MYPLUGIN_HELP_SITE")};
const QString prefix = QStringLiteral("com.acme.myplugin/");
for (const auto& topic : host.declaredHelpTopics(aide::PluginId{"com.acme.myplugin"})) {
    const auto rest = topic.value().mid(prefix.size());
    CHECK(site.exists(rest + QStringLiteral("/index.html")));
}
```

Topics of a Plugin without `helpBaseUrl` open on the application's site; they are in `host.application().declaredHelpTopics()` instead (see [Translations and Help](translations-and-help.md#where-the-pages-live)).

---

## Configuring the host

Pass an `ApplicationConfig` as the third argument for the rules of the application you test against, such as `requirePlugin()` or turning off a feature. The host turns `Feature::Plugins` on and sets the Install Location and the SDK info itself:

```cpp
aide::ApplicationConfig config;
config.setEnabled(aide::ApplicationConfig::Feature::ToolWindows, true);
config.requirePlugin(aide::PluginId{"com.acme.myplugin"});
aide::PluginTestHost host{aide::pluginsUnderTest(), myapplication::pluginSdkInfo(), config};
```

Some things `ApplicationConfig` can't set:

- **Language.** The Plugin's translations follow `QLocale`: set `QLocale::setDefault()` before creating the host, and restore it afterwards, to test a language.
- **Tool Windows.** Whether aIDE was built with them: check `ApplicationConfig::isAvailable(Feature::ToolWindows)` and skip otherwise.

---

## What the host does to the process

- It copies the Plugins under test into a temporary Install Location of its own, and ignores `AIDE_PLUGIN_LOCATIONS`, so no other Plugin of your build runs.
- It is a `QApplication`, so a process has one host at a time, created and used on the main thread. Create a new one per test.
- It sets up the process for tests: the `offscreen` platform unless `QT_QPA_PLATFORM` is set, an organization name and the application name `aide_plugin_test_host` unless they are set, and every `QSettings` of the process in its temporary folder in `QSettings::IniFormat`. So each host starts without stored settings, and your tests never touch the user's.
- It deletes the temporary folder when it is destroyed, except on Windows, where the Plugins' libraries stay loaded until the process exits.
- `aide::Application::disableLoggingToConsole()` before creating the host keeps the test output quiet in Debug builds.

The demo's [Sample Plugins](sample-plugins.md) have such tests, in `demo/plugins/*/tests/`.
