# Services

For client developers: how your application offers its own functionality to Plugins. Plugin authors find the lookup side in [Writing a Plugin](writing-a-plugin.md#plugin-context).

**Headers:** `aide/serviceid.hpp`, `aide/servicepublisherinterface.hpp`, `aide/servicesinterface.hpp`, `aide/registration.hpp`

---

## What a Service is

A Service is a plain C++ interface that your application or a Plugin publishes, and that Plugins look up by type. It needs no `QObject` or macro, only its Service ID: an ID text and a whole-number version. The demo's Service, from its Plugin SDK:

```cpp
#include <aide/registration.hpp>
#include <aide/serviceid.hpp>

namespace demo
{
    class WorkspaceService
    {
    public:
        static constexpr aide::ServiceId serviceId{"org.aide.demo.workspace", 1};

        virtual ~WorkspaceService() = default;

        /// Adds text to the notification log, as a message of the workspace.
        virtual void showMessage(const QString& text) = 0;

        /// Adds an entry to the Project Tool Window; destroying the
        /// handle removes it again.
        virtual aide::Registration registerProjectItem(const QString& name) = 0;
    };
} // namespace demo
```

Put the headers of your Services into your [Plugin SDK](plugin-sdk.md), so your application and every Plugin compile against the same ones.

---

## Publishing

Publish your Services after constructing `Application` and before `startPlugins()`; later calls are refused and logged as errors:

```cpp
#include <aide/servicepublisherinterface.hpp>

// Declared before the Application, so it is destroyed after the Plugins stopped.
std::unique_ptr<demo::DemoWorkspace> workspace; // implements WorkspaceService

aide::Application app(argc, argv, config);

workspace = std::make_unique<demo::DemoWorkspace>(app.notificationManager());
app.services().publish<demo::WorkspaceService>(*workspace); // false if refused

std::ignore = app.startPlugins();
```

A Plugin finds it in `start()`:

```cpp
#include <aide/servicesinterface.hpp>

auto* workspace = context.services().find<demo::WorkspaceService>();
if (workspace == nullptr) {
    return aide::PluginStartResult::failure(tr("The demo workspace is missing"));
}
```

The rules:

- **Matching.** Services are matched by the ID text, so no C++ or Qt type information has to agree between the libraries. The version must be the same: a mismatch finds nothing, and the log names both versions. Every failed lookup is logged with the Service ID and the reason; the Plugin decides whether to fail its `start()`.
- **Versions.** Change the version when the interface changes incompatibly, and publish the old and the new one side by side to keep older Plugins working. One provider may publish several versions.
- **One provider.** Each Service ID and version has one provider: a second `publish()` returns `false` and logs an error. If many Plugins should contribute something, such as file importers, publish a [registry Service](#registry-services-and-registration) that each of them registers with.
- **IDs.** Choose your IDs freely, except the reserved prefix `aide.`. A Plugin's Service IDs must start with its Plugin ID.
- **Ownership and lifetime.** You keep owning the object; aIDE only keeps a pointer. What `find()` returns in a Plugin's `start()` stays valid until that Plugin's `stop()` returns, so your Service objects must live until the Plugins have stopped: until the application quit, or `Application` was destroyed if the event loop never ran. Declare them before `Application`, as above.
- **No comings and goings.** Nobody withdraws a Service by hand, so there are no notifications about Services that appear or disappear. What changes, such as the open document, belongs in the Service, for example `currentDocument()` and a signal.
- **Threads.** Publish and find on the GUI thread only. A Service's own functions are GUI-thread only unless its documentation says otherwise.
- **Only Plugins look up Services.** Your application calls its own objects directly.

### Services with compiled code

An interface with only pure virtual functions and inline code needs nothing but its header. A Service with signals (a `QObject` with `Q_OBJECT`) or other compiled code goes into a shared library that your application links too, and that exports the class. Pass it to `aide_add_plugin_sdk(… LIBRARIES …)`, so it is installed and exported with your Plugin SDK (see [Plugin SDK](plugin-sdk.md#creating-the-plugin-sdk)).

---

## Registry Services and Registration

When Plugins add something to your application through a Service, let them undo it by letting go of a handle. `aide::Registration` is a move-only, `[[nodiscard]]` handle that runs an undo function when it is destroyed. It is the recommended return type of every function of a registry Service:

```cpp
#include <aide/registration.hpp>

class ImporterRegistry
{
public:
    static constexpr aide::ServiceId serviceId{"com.example.importers", 1};

    aide::Registration addImporter(ImporterInterface& importer)
    {
        m_importers.push_back(&importer);
        return aide::Registration{[this, &importer] { std::erase(m_importers, &importer); }};
    }

private:
    std::vector<ImporterInterface*> m_importers;
};
```

The Plugin keeps the Registration as a member:

```cpp
class CsvPlugin : public aide::PluginInterface
{
    Q_DECLARE_TR_FUNCTIONS(CsvPlugin) // tr() without being a QObject
    // ...
private:
    CsvImporter m_importer;
    aide::Registration m_importerRegistration;
};

aide::PluginStartResult CsvPlugin::start(aide::PluginContext& context)
{
    auto* importers = context.services().find<ImporterRegistry>();
    if (importers == nullptr) { return aide::PluginStartResult::failure(tr("No importers")); }
    m_importerRegistration = importers->addImporter(m_importer);
    return aide::PluginStartResult::success();
}
```

So the registration is undone at the latest when aIDE destroys the Plugin object after `stop()`, and nothing in your application calls into a stopped Plugin, even if the Plugin author forgets to clean up. aIDE can't remove what a Plugin added to your Services itself: it only sees the contributions made through the Plugin Context.

- `reset()` undoes a registration early; `isActive()` tells whether there is one left.
- A default-constructed or moved-from Registration undoes nothing; assigning a new one undoes the old one first.
- The undo function must not throw.
- Capture only what outlives every Plugin, usually the registry itself.

The demo's `WorkspaceService::registerProjectItem()` works this way: the Sample Plugin adds an entry to the Project Tool Window, and it disappears when the Plugin stops.

---

## Services of Plugins

A Plugin can publish Services for the Plugins that depend on it, during its own `start()` only. aIDE withdraws them after the Plugin's `stop()` or a failed `start()`, when its dependents have already stopped. Another Plugin finds them only if it declares a [Plugin Dependency](writing-a-plugin.md#plugin-dependencies) on the provider; without it, `find()` returns `nullptr` and logs the dependency to declare. Your own Services need no declaration.

A Plugin that publishes a Service ships its header like any library would, with no aIDE helper: a plain INTERFACE target with the header, installed and exported as a CMake package of its own:

```cmake
# In the providing Plugin's project, e.g. com.acme.charts
add_library(charts_api INTERFACE)
add_library(Acme::ChartsApi ALIAS charts_api)
target_sources(charts_api INTERFACE
  FILE_SET HEADERS BASE_DIRS include FILES include/acme/chartservice.hpp)
target_link_libraries(charts_api INTERFACE MyApplication::PluginSdk)

install(TARGETS charts_api EXPORT AcmeChartsApiTargets FILE_SET HEADERS)
install(EXPORT AcmeChartsApiTargets NAMESPACE Acme::
        DESTINATION lib/cmake/AcmeChartsApi)
# ... plus an AcmeChartsApiConfig.cmake that finds MyApplicationPluginSdk and
# includes AcmeChartsApiTargets.cmake
```

The dependent Plugin links `Acme::ChartsApi`, includes `<acme/chartservice.hpp>`, and lists `com.acme.charts` in its `dependencies`. The demo's Sample Plugin publishes such a Service in-tree, and Sample Companion uses it.

---

## Testing your Services with your Plugins

The [Plugin Test Host](writing-a-plugin.md#testing-a-plugin) starts real Plugins in a test. Publish your real Services, or stand-ins, on `host.services()` before `host.startPlugins()`, for example to check that your Required Plugins start against the Services of this release.
