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

`Aide::AideApplication` pulls in all transitive dependencies. Link `Aide::AideWidgets` as well if you use the widgets in `aide/gui/widgets/` directly.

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
`keymap.md`, `notifications.md`, `notifications-tool-window.md`,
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
| `AIDE_ENABLE_CRASH_HANDLER` | `OFF` | Build the crash handler component (see below) |
| `AIDE_ALLOW_STATIC_QT` | `OFF` | Allow a static Qt; only with a commercial Qt license or if you meet the LGPL relinking requirements |
| `AIDE_ALLOW_STATIC_ADS` | `OFF` | Allow a static Qt-Advanced-Docking-System (see below) |

Set them on the CMake command line (`-DAIDE_ENABLE_TOOL_WINDOWS=ON`) or in your `CMakeLists.txt`, before your first `find_package()` call, because that call runs `conan install` when you use the Conan provider:

```cmake
set(AIDE_ENABLE_TOOL_WINDOWS ON CACHE BOOL "" FORCE)
```

The demo and the tests are built only when aIDE is the top-level project.

### Tool Windows component

Tool Windows (`ApplicationConfig::Feature::ToolWindows`) are an optional build component, because they need [Qt-Advanced-Docking-System](https://github.com/githubuser0xFFFF/Qt-Advanced-Docking-System) (ADS, LGPL-2.1). Without `AIDE_ENABLE_TOOL_WINDOWS=ON`, ADS is neither fetched nor linked, and enabling the feature at runtime has no effect (`ApplicationConfig::isAvailable()` tells which build you have).

With the component on, aIDE looks for the CMake package `qtadvanceddocking-qt6` (target `ads::qtadvanceddocking-qt6`). aIDE's presets turn the component on. aIDE's own Conan integration (`conan_provider.cmake`) first looks for an installed `qtadvanceddocking-qt6` (for example Debian/Ubuntu's `libqt-advanced-docking-system-dev`, or one under `CMAKE_PREFIX_PATH`) and uses it when found. Otherwise it exports the local recipe in `conan/recipes/qt-advanced-docking-system` as `qt-advanced-docking-system/5.1.1@aide/system-qt` and sets the `tool_windows` option of `conanfile.py`. That recipe builds ADS from source against the **system Qt** you build aIDE with, so no second Qt is downloaded or built. It finds that Qt through `CMAKE_PREFIX_PATH`, `Qt6_DIR`, or Qt on `PATH`. On Linux, ADS needs the Qt private GUI headers (for example Ubuntu's `qt6-base-private-dev` or Fedora's `qt6-qtbase-private-devel`; the Qt online installer and aqt include them) and the libxcb headers (`libxcb1-dev`, `libxcb-devel`). To use this fallback from your own project, copy aIDE's `conanfile.py` and `conan/recipes/` next to `conan_provider.cmake`, instead of writing the `conanfile.txt` from step 1. Other build setups provide `qtadvanceddocking-qt6` themselves.

ADS is LGPL-2.1, so aIDE links it **dynamically**, as it does Qt. Configuring against a static ADS fails unless you set `AIDE_ALLOW_STATIC_ADS=ON`, which you should do only if you meet the LGPL relinking requirements. An installed aIDE built with the component requires `qtadvanceddocking-qt6` from its package config, and sets `AIDE_ENABLE_TOOL_WINDOWS` for you.

CI tests an installed aIDE with Tool Windows, consumed through `find_package()`, on Linux only (the install-and-test job).

### Crash handler component

The crash handler (`ApplicationConfig::Feature::CrashHandler`) is an optional build component, because it needs [Sentry's fork of Crashpad](https://github.com/getsentry/crashpad). Without `AIDE_ENABLE_CRASH_HANDLER=ON`, Crashpad is neither fetched nor linked, and enabling the feature at runtime has no effect. aIDE's presets turn the component on.

aIDE's own Conan integration (`conan_provider.cmake`) exports the local recipe in `conan/recipes/sentry-crashpad` as `sentry-crashpad/0.17.8@aide/stacktrace` and sets the `crash_handler` option of `conanfile.py`. ConanCenter's package doesn't work, because it is built without stack traces. To use the recipe from your own project, copy the files named under [Tool Windows component](#tool-windows-component). Other build setups provide the CMake package `crashpad` (target `crashpad::client`) themselves, built with `CRASHPAD_ENABLE_STACKTRACE=ON`.

An installed static aIDE built with the component requires `crashpad` from its package config; a shared one contains it. Either way the package config sets `AIDE_ENABLE_CRASH_HANDLER` for you.
