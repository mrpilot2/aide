# ApplicationConfig

`ApplicationConfig` is a consumer-facing set of feature toggles handed to `aide::Application` (or `ApplicationBuilder`) at construction time. It declares which of aIDE's built-in features the application uses.

**Header:** `aide/applicationconfig.hpp`

Every feature defaults to enabled, so a zero-configuration application behaves exactly like plain aIDE — with four exceptions (see below) that default to disabled.

---

## Passing a config at construction

```cpp
aide::ApplicationConfig config;
config.setEnabled(aide::ApplicationConfig::Feature::ShowLogInFileManagerAction, true);

const aide::Application app(argc, argv, config);
```

`setEnabled()` returns `*this`, so calls chain fluently:

```cpp
aide::ApplicationConfig config;
config.setEnabled(aide::ApplicationConfig::Feature::ReportBugAction, true)
      .setEnabled(aide::ApplicationConfig::Feature::ViewFullscreenAction, false);
```

The active config is readable back via `app.config()`.

---

## Available features

| `Feature` | Default | Description |
|---|---|---|
| `ViewFullscreenAction` | enabled | View menu with a checkable Full Screen action bound to F11; without the feature aIDE creates no View menu |
| `ShowLogInFileManagerAction` | **disabled** | Help → "Show Log in \<File Manager\>" action |
| `ReportBugAction` | **disabled** | Help → "Report Bug in aIDE" action |
| `Help` | enabled | Web-based End-User Help; only active once a Help Base URL is set (see [Help API](../help/index.md)) |
| `ToolWindows` | **disabled** | The main window hosts a docking layout for Tool Windows around the central widget; needs the Tool Windows build component |
| `Plugins` | **disabled** | `Application::startPlugins()` loads and starts the Plugins found in the Install Locations; needs a shared aIDE (see [Plugins](#plugins)) |

`ShowLogInFileManagerAction` and `ReportBugAction` default to disabled because they expose concepts (the log file location, aIDE's own issue tracker) that end users of most aIDE-based applications have no reason to know about. Enable them for developer-facing tools.

```cpp
[[nodiscard]] bool isEnabled(Feature feature) const;
```

`isEnabled()` returns the consumer's override if one was set via `setEnabled()`, otherwise the feature's built-in default.

`ToolWindows` defaults to disabled so existing applications keep their main window unchanged. It is only available when aIDE was built with the Tool Windows component (`AIDE_ENABLE_TOOL_WINDOWS`, see [Installation](../getting-started/installation.md#tool-windows-component)). In a build without it, `setEnabled(Feature::ToolWindows, true)` logs a warning and `isEnabled()` stays `false`:

```cpp
[[nodiscard]] static bool isAvailable(Feature feature);
```

`isAvailable()` tells whether the build provides a feature at all; only `ToolWindows` and `Plugins` depend on the build. With `ToolWindows` on, `setCentralWidget()` and Banners work as before: call `setCentralWidget()` through `MainWindowInterface` (as `Application::mainWindow()` returns it), which puts your widget into the central area of the docking layout. Calling `QMainWindow::setCentralWidget()` through a `QMainWindow` pointer would replace the docking layout itself.

---

## Plugins

A Plugin is a separately built shared library that adds to your application at run time. Plugins need aIDE built as shared libraries (`BUILD_SHARED_LIBS=ON`); with a static aIDE, enabling `Feature::Plugins` logs a warning and the application runs without Plugins.

```cpp
aide::ApplicationConfig config;
config.setEnabled(aide::ApplicationConfig::Feature::Plugins, true)
      .addPluginLocation("plugins");

aide::Application app(argc, argv, config);
app.mainWindow()->show();
app.startPlugins();
return aide::Application::exec();
```

An Install Location is an absolute path or relative to the application's folder. aIDE looks for one folder per Plugin directly inside it, and there is no default Install Location. See [Application Lifecycle](application-lifecycle.md#plugins) for when Plugins start and stop.

A Plugin implements `aide::PluginInterface` (`aide/plugininterface.hpp`), describes itself in a `plugin.json`, and is built with `aide_add_plugin()`, which comes with aIDE's CMake package:

```json
{
  "id": "com.acme.cadtools",
  "name": "CAD Tools",
  "version": "1.0.0",
  "vendor": "Acme"
}
```

```cmake
aide_add_plugin(
  cadtools
  DESCRIPTOR plugin.json
  CLASS acme::CadToolsPlugin
  HEADER cadtoolsplugin.hpp
  SOURCES cadtoolsplugin.cpp
)
```

```cpp
// cadtoolsplugin.hpp
#include <aide/plugininterface.hpp>

namespace acme
{
    class CadToolsPlugin : public aide::PluginInterface
    {
    public:
        aide::PluginStartResult start(aide::PluginContext& context) override;
        void stop() override;
    };
} // namespace acme
```

`start()` returns `aide::PluginStartResult::success()`, or `failure(reason)` with a text for the user. The `aide::PluginContext` gives the Plugin its own descriptor and stays valid until `stop()` returns.

The library is written to `${CMAKE_BINARY_DIR}/plugins/<Plugin ID>/`, so `${CMAKE_BINARY_DIR}/plugins` works as an Install Location during development.

---

## Overriding the URL launcher

`ReportBugAction` (and any other feature that opens a URL) uses an OS-backed launcher by default. Substitute your own:

```cpp
class MyUrlLauncher : public aide::UrlLauncherInterface
{
public:
    bool openUrl(const std::string& url) const override
    {
        // custom handling, e.g. routing through an embedded browser
        return true;
    }
};

aide::ApplicationConfig config;
config.setUrlLauncher(std::make_shared<MyUrlLauncher>());
```

`urlLauncher()` returns `nullptr` if no override was set, in which case callers fall back to the default OS-backed launcher.

---

## Help

Help opens Help Pages from the client's own web help in the browser. It is **active** only when `Feature::Help` is enabled (the default) **and** a Help Base URL is set:

```cpp
aide::ApplicationConfig config;
config.setHelpBaseUrl(QUrl("https://example.com/help"))
      .remapHelpTopic(aide::HelpTopicId{"keymap"}, aide::HelpTopicId{"shortcuts"})
      .disableHelpTopic(aide::HelpTopicId{"notifications"})
      .declareHelpTopic(aide::HelpTopicId{"workspace"});
```

The help calls on `ApplicationConfig` are `setHelpBaseUrl()` / `helpBaseUrl()`, `remapHelpTopic()` / `remappedHelpTopic()`, `disableHelpTopic()` / `isHelpTopicDisabled()` and `declareHelpTopic()` / `declaredWidgetHelpTopics()`. Their rules, together with Help Topic IDs, settings page and widget topics and the matching `Application` calls, are described in the [Help API](../help/index.md) chapter.

---

## Appearance

Client Tokens, client QSS and Themes registered on the config are in place before aIDE applies the persisted Theme for the first time, so it is applied once, complete, at startup:

```cpp
aide::ApplicationConfig config;
config.defineToken("dps-bar", QColor(lightDpsBar), QColor(darkDpsBar))
      .addStyleSheet("QProgressBar#dpsBar::chunk { background: ${dps-bar}; }")
      .registerTheme(myTheme());
```

`appearanceRegistrations()` returns everything registered, in order. Writing Themes, Client Tokens and client QSS is described in [Themes and Styling](../core/themes.md).

---

## Value semantics

`ApplicationConfig` is an ordinary copyable value with a private implementation (pImpl), so its binary layout stays stable as new toggles are added — extending it is an additive enum value plus a default-table entry, never a public layout change. Copies deep-copy their overrides, so a copy can be modified without affecting the original.
