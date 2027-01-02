# Installation

The recommended way to consume aIDE is via CMake's `FetchContent`. aIDE requires `fmt` and `spdlog` as dependencies; the easiest way to provide them is via Conan 2.

---

## Step 1 — Set up Conan (recommended)

aIDE needs `fmt` and `spdlog`. The easiest way to provide them is the `conan_provider.cmake` hook aIDE uses itself. Copy [`conan_provider.cmake`](https://github.com/mrpilot2/aide/blob/main/conan_provider.cmake) into your project's root directory and reference it in your top-level `CMakeLists.txt` **before the `project()` call**:

```cmake
set(CMAKE_PROJECT_TOP_LEVEL_INCLUDES
    "${CMAKE_SOURCE_DIR}/conan_provider.cmake"
)
```

Create a `conanfile.txt` **in the same directory as `conan_provider.cmake`** (the provider looks for the conanfile next to itself) that includes at minimum:

```ini
[requires]
fmt/12.1.0
spdlog/1.17.0

[generators]
CMakeDeps
```

!!! tip
    If you already use another package manager (vcpkg, CPM, system packages), you can provide `fmt` and `spdlog` through it instead of Conan.

---

## Step 2 — Fetch and link aIDE

Add the following to your `CMakeLists.txt`:

```cmake
include(FetchContent)

FetchContent_Declare(
    aide
    GIT_REPOSITORY https://github.com/mrpilot2/aide.git
    GIT_TAG        main   # better: pin a commit hash
)
FetchContent_MakeAvailable(aide)

target_link_libraries(my_app PRIVATE Aide::AideApplication)
```

`Aide::AideApplication` pulls in all transitive dependencies. Link `Aide::AideWidgets` as well if you use the widgets in `aide/gui/widgets/` directly. A command-line tool links `Aide::AideCoreApplication` instead, which needs neither Qt Gui nor Qt Widgets; see [Command-line tools](../fundamentals/application-lifecycle.md#command-line-tools-aidecoreapplication). `find_package(AideQt6)` still looks for Qt Widgets (and, with Tool Windows, Qt-Advanced-Docking-System), because the package's other targets need them, so their development files must be installed even for such a tool.

!!! note
    This guide describes `main`. The last tagged version, `v0.3.1`, has an older, incompatible API and was still licensed under the GPLv3; aIDE is now MIT-licensed.

---

## Step 3 — Include headers

aIDE headers are namespaced under `aide/`. A minimal include set for a typical consumer:

```cpp
#include <aide/application.hpp>
#include <aide/applicationconfig.hpp>
#include <aide/mainwindowinterface.hpp>
#include <aide/actionregistryinterface.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/settings/settingspage.hpp>
#include <aide/settings/settingspageregistry.hpp>
#include <aide/aidesettingsprovider.hpp>
#include <aide/menucontainerinterface.hpp>
#include <aide/aideconstants.hpp>
```

---

## End-User Help pages

aIDE ships End-User Help pages for its built-in Help Topics (`appearance.md`,
`keymap.md`, `notifications.md`, `plugins.md`, `notifications-tool-window.md`,
`log-tool-window.md`) and a general `tool-windows.md`, pinned to the linked aIDE version. The CMake
variable **`AIDE_HELP_DIR`** holds the absolute path of their directory, both
after `FetchContent_MakeAvailable(aide)` and after `find_package(AideQt6)`;
the installed pages belong to the `Help` install component. The installed
package config sets `AIDE_HELP_DIR` even when that component was not
installed; a help site built from it then fails on the missing pages. See
[Building the Help Site](../help/help-site.md) for how to include them in your
own help site.

---

## Requirements

| Dependency | Minimum version |
|---|---|
| CMake | 3.26 |
| C++ compiler | C++20 with `<format>`, e.g. GCC 13+, Clang 17+, or Visual Studio 2022 |
| Qt | 6.5+ |
| Conan | 2.x *(if using the Conan integration)* |

CI builds and tests with Qt 6.9 on Linux, macOS and Windows. Configuring fails if the compiler's standard library has no `<format>`.

---

## CMake options

The following options apply when consuming aIDE via `FetchContent`:

| Option | Default | Description |
|---|---|---|
| `AIDE_ENABLE_HARDENING` | `OFF` | Enable compiler hardening flags |
| `AIDE_ENABLE_IPO` | `OFF` | Enable link-time optimization |
| `AIDE_ENABLE_TOOL_WINDOWS` | `OFF` | Build the Tool Windows component (see below) |
| `AIDE_ALLOW_STATIC_QT` | `OFF` | Allow a static Qt; only with a commercial Qt license or if you meet the LGPL relinking requirements |
| `AIDE_ALLOW_STATIC_ADS` | `OFF` | Allow a static Qt-Advanced-Docking-System (see below) |
| `AIDE_INSTALL_ADS` | `ON` for a Conan ADS, `OFF` for an installed one | Install the Qt-Advanced-Docking-System library with a shared aIDE (see below) |

Set them on the CMake command line (`-DAIDE_ENABLE_TOOL_WINDOWS=ON`) or in your `CMakeLists.txt`, before your first `find_package()` call, because that call runs `conan install` when you use the Conan provider:

```cmake
set(AIDE_ENABLE_TOOL_WINDOWS ON CACHE BOOL "" FORCE)
```

The demo and the tests are built only when aIDE is the top-level project.

### Tool Windows component

Tool Windows (`ApplicationConfig::Feature::ToolWindows`) are an optional build component, because they need [Qt-Advanced-Docking-System](https://github.com/githubuser0xFFFF/Qt-Advanced-Docking-System) (ADS, LGPL-2.1). Without `AIDE_ENABLE_TOOL_WINDOWS=ON`, ADS is neither fetched nor linked, and enabling the feature at runtime has no effect (`ApplicationConfig::isAvailable()` tells which build you have).

With the component on, aIDE looks for the CMake package `qtadvanceddocking-qt6` (target `ads::qtadvanceddocking-qt6`). aIDE's presets turn the component on. aIDE's own Conan integration (`conan_provider.cmake`) first looks for an installed `qtadvanceddocking-qt6` (for example Debian/Ubuntu's `libqt-advanced-docking-system-dev`, or one under `CMAKE_PREFIX_PATH`) and uses it when found. Otherwise it exports the local recipe in `conan/recipes/qt-advanced-docking-system` as `qt-advanced-docking-system/5.1.1@aide/system-qt` and sets the `tool_windows` option of `conanfile.py`. That recipe builds ADS from source against the **system Qt** you build aIDE with, so no second Qt is downloaded or built. It finds that Qt through `CMAKE_PREFIX_PATH`, `Qt6_DIR`, or Qt on `PATH`. On Linux, ADS needs the Qt private GUI headers (for example Ubuntu's `qt6-base-private-dev` or Fedora's `qt6-qtbase-private-devel`; the Qt online installer and aqt include them) and the libxcb headers (`libxcb1-dev`, `libxcb-devel`). To use this fallback from your own project, copy aIDE's `conanfile.py` and `conan/recipes/` next to `conan_provider.cmake`, instead of writing the `conanfile.txt` from step 1. Other build setups provide `qtadvanceddocking-qt6` themselves.

ADS is LGPL-2.1, so aIDE links it **dynamically**, as it does Qt. Configuring against a static ADS fails unless you set `AIDE_ALLOW_STATIC_ADS=ON`, which you should do only if you meet the LGPL relinking requirements. An installed aIDE built with the component sets `AIDE_ENABLE_TOOL_WINDOWS` for you. Its package config requires `qtadvanceddocking-qt6`, unless ADS was installed with it (see below).

A shared `libAideGui` looks for ADS in its own folder: its install run path is `$ORIGIN` on Linux and `@loader_path` on macOS, and on Windows the DLLs share the `bin` folder. So with `AIDE_INSTALL_ADS=ON`, installing a shared aIDE, on its own or through `FetchContent` with your application, also installs:

- the ADS runtime library under the name the loader looks for (its SONAME link, for example `libqtadvanceddocking-qt6.so.5`, and the file it points to) into `CMAKE_INSTALL_LIBDIR`, or the DLL into `CMAKE_INSTALL_BINDIR` on Windows. Each build configuration installs its own library, also with a multi-config generator;
- the ADS license texts into `<docdir>/licenses/qt-advanced-docking-system`.

The installed application then starts without the Conan cache of the build machine and without `LD_LIBRARY_PATH`, also after you move the installation. ADS stays a separate shared library that users can replace, as the LGPL-2.1 requires. Its headers and CMake package aren't installed, and aren't needed: the installed package config links clients and plugins against the ADS library installed with aIDE, through one `AideAdsRuntime-<config>.cmake` per build configuration. So clients and plugins configure, link and start without a `qtadvanceddocking-qt6` package on the machine. Without that file (a system ADS, `AIDE_INSTALL_ADS=OFF`), `find_package(AideQt6)` requires `qtadvanceddocking-qt6`, as before; a static aIDE always does.

The option defaults to `ON` when ADS comes from Conan, and to `OFF` when aIDE uses an installed `qtadvanceddocking-qt6`, because a distribution package should depend on the system's ADS instead. If a build folder switches between the two, the default follows, unless you set the option to the other value. It has no effect for a static aIDE, a static ADS, or without the Tool Windows component. It doesn't install Qt.

CI tests an installed aIDE with Tool Windows, consumed through `find_package()`, on Linux only (the install-and-test job). For the shared installation it also checks, with `tools/check-installed-ads.sh`, that `libAideGui` finds ADS in the installation and not in the Conan cache, and builds the demo and the Sample plugin against it with `find_package(qtadvanceddocking-qt6)` disabled.

### Plugins

[Plugins](../plugins/index.md) need aIDE built as shared libraries: set `BUILD_SHARED_LIBS=ON`, or use a `*-shared-*` preset. There is no separate option. With a static aIDE, `ApplicationConfig::isAvailable(Feature::Plugins)` is `false`.

Both `FetchContent_MakeAvailable(aide)` and `find_package(AideQt6)` provide the CMake functions `aide_add_plugin_sdk()`, `aide_add_plugin()`, `aide_install_plugin()` and `aide_add_plugin_test()`; with a static aIDE they stop with an error. Create your application's Plugin SDK with the first (see [Plugin SDK](../plugins/plugin-sdk.md)).
