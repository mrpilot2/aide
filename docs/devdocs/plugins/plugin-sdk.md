# Plugin SDK

For client developers: the package your Plugin authors build against. It holds the headers of your [Services](services.md), your application ID and your Plugin API Version, and it is tied to the exact aIDE and Qt your application uses. One CMake call creates it, so these values come from one place for your application and for every Plugin.

---

## Creating the Plugin SDK

```cmake
project(MyApplication VERSION 2.3.1)

find_package(AideQt6 REQUIRED)   # or FetchContent, see Installation

aide_add_plugin_sdk(
  PluginSdk
  NAMESPACE MyApplication::
  PACKAGE MyApplicationPluginSdk
  APPLICATION_ID com.example.myapplication
  PLUGIN_API_VERSION 4
  HEADERS
    BASE_DIRS include
    FILES include/myapplication/documentservice.hpp
  LIBRARIES myapplication_services
  DEPENDENCIES "Qt6 COMPONENTS Network"
)

target_link_libraries(myapplication PRIVATE MyApplication::PluginSdk)
```

| Argument | Meaning |
|----------|---------|
| `<target>` | An INTERFACE library, also available as `<NAMESPACE><target>`, here `MyApplication::PluginSdk` |
| `NAMESPACE`, `PACKAGE` | Plugin authors use `find_package(MyApplicationPluginSdk)` and link `MyApplication::PluginSdk` |
| `APPLICATION_ID` | Identifies your application. Same syntax as a Plugin ID: at least two segments of `a-z`, `0-9`, `_` and `-`, separated by dots. Never change it: every Plugin built for it would become Incompatible |
| `PLUGIN_API_VERSION` | The version of what you offer to Plugins; your `PROJECT_VERSION` by default. Letters, digits and `. _ + -`, compared as a text, so `4` and `4.0` differ. See [Choosing a Plugin API Version](#choosing-a-plugin-api-version) |
| `HEADERS` | The headers of your Services, given like a file set in `target_sources()` |
| `LIBRARIES` | Shared libraries of your project that the Services need, such as one with a `QObject` Service. They and their header file sets are linked, installed and exported with the Plugin SDK, so don't export them elsewhere |
| `DEPENDENCIES` | The packages your `LIBRARIES` and `HEADERS` need beyond aIDE and what it finds (`Qt6::Core`, `Qt6::Widgets`, spdlog and fmt): one quoted text per package with the arguments of `find_dependency()`, such as `"Qt6 COMPONENTS Network Sql"` or `"OpenSSL 3"`. Separate the arguments with spaces, not semicolons. An empty entry is a configure error |

The demo's Plugin SDK is in [`demo/sdk/CMakeLists.txt`](https://github.com/mrpilot2/aide/blob/main/demo/sdk/CMakeLists.txt).

### Passing it to the application

Link the target to your application too, so both sides use the same headers. It generates the header `<MyApplicationPluginSdk/pluginsdkinfo.hpp>`, which defines `pluginSdkInfo()` in the C++ namespace `NAMESPACE` in lower case, here `myapplication`. Pass its result to `ApplicationConfig::setPluginSdk()`:

```cpp
#include <MyApplicationPluginSdk/pluginsdkinfo.hpp>

config.setEnabled(aide::ApplicationConfig::Feature::Plugins, true)
      .setPluginSdk(myapplication::pluginSdkInfo());
```

Don't write an `aide::PluginSdkInfo` by hand. With `Feature::Plugins` on and no Plugin SDK set, no Plugin runs, and an error is logged.

### The installed package

Installing your project installs the CMake package `PACKAGE`:

- Its version is your `PROJECT_VERSION`, and only that exact version is compatible. Use a `PROJECT_VERSION` of at most three parts: CMake ignores a fourth one when it compares the versions of packages.
- It requires exactly the aIDE you built with, and so its Qt, spdlog and fmt.
- It provides `aide_add_plugin()`, `aide_install_plugin()`, `aide_add_plugin_test()` and the library `Aide::AidePluginTesting` with the [Plugin Test Host](testing.md), so it is usually all a Plugin author has to find.
- It finds your `DEPENDENCIES` in the given order, after aIDE. List every package your `LIBRARIES` publicly link beyond aIDE, `Qt6::Core`, `Qt6::Widgets`, spdlog and fmt, for example `Qt6::Network`: your own build works without it, but a Plugin author's project then fails, naming a target that nothing finds.

A Plugin author then writes:

```cmake
find_package(MyApplicationPluginSdk 2.3.1 REQUIRED)

aide_add_plugin(
  myplugin
  SDK MyApplication::PluginSdk
  DESCRIPTOR plugin.json
  CLASS acme::MyPlugin
  HEADER myplugin.hpp
  SOURCES myplugin.cpp
)
```

The Plugin SDK holds no documentation: you document it for your authors (see [the checklist](#what-to-document-for-your-plugin-authors)).

---

## Compatibility

aIDE and Plugins share C++ types, so a Plugin only runs in the application it was built for, with an aIDE that was built the same way. `aide_add_plugin()` records what your Plugin SDK declares and what your aIDE was built with in the Plugin; nobody types these values by hand:

| Must be equal | Notes |
|---------------|-------|
| Application ID | From the Plugin SDK |
| Plugin API Version | From the Plugin SDK; exact text match |
| aIDE version | The git revision is only shown |
| Qt version | Including the patch version, against the Qt aIDE was **built** with. `aide_add_plugin()` stops with an error if it finds another Qt |
| spdlog and fmt versions | aIDE's logging macros compile spdlog code into the Plugin |
| C++ ABI, standard library and its layout settings (`_GLIBCXX_USE_CXX11_ABI`, `_GLIBCXX_DEBUG`, `_LIBCPP_ABI_VERSION`) | The compiler and its version are only shown |
| MSVC runtime and `_ITERATOR_DEBUG_LEVEL` | MSVC only: a Debug Plugin doesn't run in a Release application |

A Plugin compiled with other settings than aIDE fails to build, with a message that names the difference (`aIDE was built with _GLIBCXX_DEBUG 0`).

Your application compares the recorded values before it loads a Plugin. If they differ or are missing, the Plugin is Incompatible: none of its code runs, the log names every difference with the expected and the found value, and one notification lists all incompatible Plugins with a plain reason, such as "Built for My Application plugin API 3, this version needs 4". The notification appears again only when the set of incompatible Plugins changes. The Enabled Choice is kept. There is no way to load an incompatible Plugin anyway; it must be rebuilt against the application's Plugin SDK.

### Choosing a Plugin API Version

The Plugin API Version says which Plugins fit. Since aIDE has no stable binary interface (see [Limits](limits.md#no-stable-binary-interface)), two policies work:

| Policy | `PLUGIN_API_VERSION` | Consequence |
|--------|----------------------|-------------|
| **Per release** (the default) | left out: your `PROJECT_VERSION` | Every release needs rebuilt Plugins. Simple and always safe |
| **Per API change** | an explicit value such as `4`, raised whenever something Plugins compile against changes | Plugins keep working across your releases while the value stays. You must raise it on every change of your Service headers, **and** whenever you move to another aIDE, Qt, spdlog or fmt, or change compiler settings; the other compatibility checks refuse old Plugins anyway then, but with a less helpful reason |

With the second policy, the package version still is your `PROJECT_VERSION`, and `find_package()` accepts only that exact version, so authors build against the Plugin SDK of the release they target.

---

## What to document for your Plugin authors

The author pages of this chapter are generic, so you can link to them. Document what is yours:

- [ ] **Your Services:** which there are, their Service IDs and versions, what each function does, which are GUI-thread only, and which return an `aide::Registration`.
- [ ] **Your application ID and Plugin API Version policy:** which releases a Plugin built against your Plugin SDK runs in, and when authors must rebuild.
- [ ] **Where to get the Plugin SDK:** the package name and version, where it is installed, and the packages its `DEPENDENCIES` find, which authors must have installed.
- [ ] **Your Install Locations:** where users and your installer put Plugins on each platform (see [Suggested Install Locations](enabling.md#suggested-install-locations)), and whether `AIDE_PLUGIN_LOCATIONS` is honoured.
- [ ] **Your Required Plugins** and Plugins disabled by default, and whether your filter refuses some Plugins.
- [ ] **Your menus and IDs:** the IDs of the menus Plugins may add to (the demo publishes `demo::demoMenuId()` in its SDK), and your Plugin Groups.
- [ ] **Supported compilers and build configuration:** compiler and standard library per platform, the build type (on Windows, Release or RelWithDebInfo to match a Release application, see [Limits](limits.md#msvc-debug-and-release)), and the macOS Team ID or entitlement policy (see [macOS signing](enabling.md#macos-signing-and-library-validation)).
- [ ] **Help:** whether Plugins should bring their own help site (`helpBaseUrl`) or you host their pages on yours.
- [ ] A link to the author pages, starting with [Writing a Plugin](writing-a-plugin.md), and to [Limits](limits.md).
