# Dependencies

For Plugin authors: how a Plugin declares the other Plugins it needs, uses their Services, and publishes its own for the Plugins that depend on it.

---

## Declaring Plugin Dependencies

`dependencies` in `plugin.json` lists the Plugins a Plugin needs, by Plugin ID:

```json
"dependencies": [
  { "id": "com.acme.core", "version": "1.2.0" },
  { "id": "com.acme.charts", "optional": true }
]
```

| Field | Required | Meaning |
|-------|----------|---------|
| `id` | yes | The Plugin ID of the dependency |
| `version` | no | `major.minor.patch`: the same major version and at least this one, here 1.2.0 up to, but not including, 2.0.0. Without it any version will do |
| `optional` | no | `true` for an [Optional Dependency](#optional-dependencies) |

`aide_add_plugin()` refuses a malformed entry, a dependency of a Plugin on itself and a Plugin ID listed twice. The application treats them as a malformed required field, so the Plugin is Invalid, and ignores unknown fields of an entry.

---

## Required dependencies

- A Plugin runs only while its required dependencies run. aIDE starts them first, and stops the Plugin before them.
- If one isn't there, is disabled, has another version or doesn't run, the Plugin isn't loaded. It is Not running with a reason that names the dependency, such as "Needs Acme Core ≥ 1.2.0, found 1.1.0". Its Enabled Choice stays as it is, so it runs again once the dependency does.
- When the user disables a dependency on the Plugins settings page, aIDE asks first and then stops the Plugin too; when the user enables a Plugin whose dependencies are disabled, aIDE asks first as well.
- The required dependencies of a [Required Plugin](enabling.md#which-plugins-run) are required too, transitively.

## Optional Dependencies

With `"optional": true` the Plugin runs without the dependency too:

- If the dependency is enabled, runs and has a version in the range, it starts first, and its Services can be found.
- Otherwise the Plugin starts without it; an out-of-range version is logged.
- When the user switches an Optional Dependency on or off while the Plugin runs, aIDE restarts the Plugin with a new object, so `start()` sees the new situation. If the Plugin [refuses to stop](writing-a-plugin.md#refusing-to-stop) or declares [`requiresRestart`](writing-a-plugin.md#requiresrestart), it is marked "restart required" instead.

So check in `start()` whether the Service is there, and work without it:

```cpp
m_charts = context.services().find<acme::ChartService>(); // nullptr without Charts
if (m_charts != nullptr) { addChartActions(context); }
```

## Cycles

Dependency cycles, Optional Dependencies included, make every Plugin in the cycle Failed, with the cycle as the reason. A disabled Plugin is in no cycle: its dependents don't start, or start without it if it is optional.

---

## Using a dependency's Services

A Plugin finds the Services of another Plugin only if it declares a dependency on it, required or optional. Without one, `find()` returns `nullptr`, and the log names the dependency to declare. The application's own Services need no declaration.

```cpp
#include <acme/chartservice.hpp>

aide::PluginStartResult ReportPlugin::start(aide::PluginContext& context)
{
    // com.acme.charts is a required dependency: it started first and
    // published its Service in its start().
    m_charts = context.services().find<acme::ChartService>();
    if (m_charts == nullptr) {
        return aide::PluginStartResult::failure(tr("Charts is missing"));
    }
    return aide::PluginStartResult::success();
}
```

The [lifetime rules of Services](services.md#publishing) hold here too: what `find()` returns in `start()` stays valid until your `stop()` returns, because aIDE stops you before it stops the provider.

---

## Publishing your own Services

A Plugin publishes Services for the Plugins that depend on it, during its own `start()` only:

```cpp
#include <aide/servicesinterface.hpp>

m_charts = std::make_unique<Charts>(); // implements acme::ChartService
context.services().publish<acme::ChartService>(*m_charts); // false if refused
```

- The Service ID must start with the Plugin ID, such as `com.acme.charts.charts`.
- The Plugin owns the object. aIDE withdraws the Service after the Plugin's `stop()` or a failed `start()`, when its dependents have already stopped, and before it destroys the Plugin object, so the object may be a member of the Plugin.
- Each Service ID and version has one provider; a second `publish()` returns `false`. The rest of the rules, such as versions and threads, are in [Services](services.md#publishing).

### Shipping your Service headers

The Plugins that use your Service compile against its header. Ship it like any library would, with no aIDE helper: a plain INTERFACE target with the header, installed and exported as a CMake package of its own:

```cmake
# In the providing Plugin's project, com.acme.charts
add_library(charts_api INTERFACE)
add_library(Acme::ChartsApi ALIAS charts_api)
target_sources(charts_api INTERFACE
  FILE_SET HEADERS BASE_DIRS include FILES include/acme/chartservice.hpp)
target_link_libraries(charts_api INTERFACE MyApplication::PluginSdk)

target_link_libraries(charts PRIVATE Acme::ChartsApi) # the Plugin itself

install(TARGETS charts_api EXPORT AcmeChartsApiTargets FILE_SET HEADERS)
install(EXPORT AcmeChartsApiTargets NAMESPACE Acme::
        DESTINATION lib/cmake/AcmeChartsApi)
# ... plus an AcmeChartsApiConfig.cmake that finds MyApplicationPluginSdk and
# includes AcmeChartsApiTargets.cmake
```

The dependent Plugin finds the package, links `Acme::ChartsApi`, includes `<acme/chartservice.hpp>`, and lists `com.acme.charts` in its `dependencies`.

- Keep the header to an interface with only pure virtual functions and inline code, so it needs no library. A Service with signals or other compiled code needs a shared library that both Plugins load, with the risks in [Limits](limits.md#library-version-conflicts); prefer a plain interface and callbacks, or an [`aide::Registration`](services.md#registry-services-and-registration) for what the dependents add.
- Raise the Service's version when its interface changes incompatibly, and publish the old and the new one side by side to keep older dependents working.
- Document your Service for the authors of dependent Plugins as the application documents its own: Service ID and version, what each function does, and the thread rules.

The demo's Sample Plugin publishes `sample::NotesService` this way, in-tree, and Sample Companion uses it (see [Sample Plugins](sample-plugins.md)).
