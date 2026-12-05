# Installation

The recommended way to consume aIDE is via CMake's `FetchContent`. aIDE requires `fmt` and `spdlog` as dependencies; the easiest way to provide them is via Conan 2.

---

## Step 1 — Set up Conan (recommended)

Copy the [`conan_provider.cmake`](https://github.com/mrpilot2/aide/blob/main/cmake/conan_provider.cmake) file from the aIDE repository into your project's `cmake/` directory, then reference it in your top-level `CMakeLists.txt` **before the `project()` call**:

```cmake
set(CMAKE_PROJECT_TOP_LEVEL_INCLUDES
    "${CMAKE_SOURCE_DIR}/cmake/conan_provider.cmake"
)
```

Create a `conanfile.txt` at your project root that includes at minimum:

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
    GIT_TAG        v0.3.0          # replace with the desired release tag
)
FetchContent_MakeAvailable(aide)

target_link_libraries(my_app PRIVATE Aide::AideApplication)
```

That is the only target you need. `Aide::AideApplication` pulls in all transitive dependencies.

---

## Step 3 — Include headers

aIDE headers are namespaced under `aide/`. A minimal include set for a typical consumer:

```cpp
#include <aide/application.hpp>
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
`keymap.md`, `notifications.md`), pinned to the linked aIDE version. The CMake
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
| CMake | 3.25 |
| C++ compiler | C++20 — GCC 10+, Clang 12+, or MSVC 2019 16.11+ |
| Qt | 6.5+ |
| Conan | 2.x *(if using the Conan integration)* |

aIDE builds and tests against Qt 6.5+ in CI.

---

## CMake options

The following options can be passed to CMake when consuming aIDE via `FetchContent`:

| Option | Default | Description |
|---|---|---|
| `AIDE_ENABLE_DEMO` | `ON` | Build the demo application |
| `AIDE_ENABLE_HARDENING` | `ON` | Enable compiler hardening flags |
| `AIDE_ENABLE_IPO` | `OFF` | Enable link-time optimization |
| `AIDE_ENABLE_TOOL_WINDOWS` | `OFF` | Build the Tool Windows component (see below) |
| `AIDE_ALLOW_STATIC_ADS` | `OFF` | Allow a static Qt-Advanced-Docking-System (see below) |

Set them with `-DAIDE_ENABLE_DEMO=OFF` on the CMake command line or via `FetchContent_Declare`'s `CMAKE_ARGS`.

### Tool Windows component

Tool Windows (`ApplicationConfig::Feature::ToolWindows`) are an optional build component, because they need [Qt-Advanced-Docking-System](https://github.com/githubuser0xFFFF/Qt-Advanced-Docking-System) (ADS, LGPL-2.1). Without `AIDE_ENABLE_TOOL_WINDOWS=ON`, ADS is neither fetched nor linked, and enabling the feature at runtime has no effect (`ApplicationConfig::isAvailable()` tells which build you have).

With the component on, aIDE looks for the CMake package `qtadvanceddocking-qt6` (target `ads::qtadvanceddocking-qt6`). aIDE's presets turn the component on. aIDE's own Conan integration (`conan_provider.cmake`) first looks for an installed `qtadvanceddocking-qt6` (for example Debian/Ubuntu's `libqt-advanced-docking-system-dev`, or one under `CMAKE_PREFIX_PATH`) and uses it when found. Otherwise it exports the local recipe in `conan/recipes/qt-advanced-docking-system` as `qt-advanced-docking-system/5.1.1@aide/system-qt` and sets the `tool_windows` option of `conanfile.py`. That recipe builds ADS from source against the **system Qt** you build aIDE with, so no second Qt is downloaded or built. It finds that Qt through `CMAKE_PREFIX_PATH`, `Qt6_DIR`, or Qt on `PATH`. On Linux, ADS needs the Qt private GUI headers (for example Ubuntu's `qt6-base-private-dev` or Fedora's `qt6-qtbase-private-devel`; the Qt online installer and aqt include them) and the libxcb headers (`libxcb1-dev`, `libxcb-devel`). Other build setups provide `qtadvanceddocking-qt6` themselves.

ADS is LGPL-2.1, so aIDE links it **dynamically**, as it does Qt. Configuring against a static ADS fails unless you set `AIDE_ALLOW_STATIC_ADS=ON`, which you should do only if you meet the LGPL relinking requirements. An installed aIDE built with the component requires `qtadvanceddocking-qt6` from its package config, and sets `AIDE_ENABLE_TOOL_WINDOWS` for you.

Tool Windows are built and tested on Linux only, including an installed aIDE consumed through `find_package()` (CI's install-and-test job). On Windows the component is not yet supported or verified: the Windows presets leave it off, and turning it on there is untested.
