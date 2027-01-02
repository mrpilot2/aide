# aIDE

> A JetBrains IntelliJ-inspired application platform for C++/Qt desktop applications.

aIDE eliminates the boilerplate of building a Qt desktop application — giving you a pre-wired action registry, settings dialog, configurable keybindings, and structured logging out of the box, so you can focus on your application's unique functionality.

Think of it as the [IntelliJ Platform](https://www.jetbrains.com/opensource/idea/), but for C++20 and Qt.

[![CI](https://github.com/mrpilot2/aide/actions/workflows/ci_main.yml/badge.svg)](https://github.com/mrpilot2/aide/actions/workflows/ci_main.yml)
[![codecov](https://codecov.io/gh/mrpilot2/aide/branch/main/graph/badge.svg)](https://codecov.io/gh/mrpilot2/aide)
[![CodeQL](https://github.com/mrpilot2/aide/actions/workflows/codeql.yml/badge.svg)](https://github.com/mrpilot2/aide/actions/workflows/codeql.yml)

[![All Contributors](https://img.shields.io/github/all-contributors/mrpilot2/aide?color=ee8449&style=flat-square)](Contributors.md)

---

## Table of Contents

- [Features](#features)
- [Roadmap](#roadmap)
- [Requirements](#requirements)
- [Integration](#integration)
- [Usage](#usage)
- [Building from Source](#building-from-source)
- [License](#license)
- [Contributing](#contributing)
- [Contributors](#contributors-)

---

## Features

- **Action Registry** — register `QAction`s under a `HierarchicalId` (e.g. `"Main Menu"/"File"/"New"`) and look them up or bind them to menus anywhere in your application
- **Settings Dialog** — a searchable, tree-structured settings UI; add your own pages with a single `app.settingsPageRegistry().addPage()` call
- **Configurable Keybindings** — per-action key sequences stored in `QSettings`, editable through the built-in Keymap settings page
- **Appearance** — System, Light and Dark Themes that follow the OS, plus your own Themes, colour tokens and style sheets built on aIDE's Design Tokens
- **Notifications** — balloons, a notification log, banners and "Got it" tooltips, with per-group settings and Do Not Disturb
- **Tool Windows** *(optional build component)* — JetBrains-style dockable panels with bars, View Modes and saved layouts, including ready-made Notifications and Log Tool Windows
- **End-User Help** — Help menu, Context Help (F1) and a Help button in the Settings dialog that open pages of your own web help
- **Structured Logging** — [spdlog](https://github.com/gabime/spdlog)-based logging behind a `LoggerInterface`, so your components stay decoupled from the logging backend
- **Translation Support** — aIDE's UI ships translated, and `TranslatorInterface` loads your application's own translation files
- **Qt6 and C++20** — built against Qt 6.5+, with an interface-driven design

The [Developer Guide](https://mrpilot2.github.io/aide) covers each of these in detail.

---

## Roadmap

The following features are planned for future releases:

- Background task management
- Version control integration
- Additional settings infrastructure

---

## Requirements

| Dependency | Minimum version |
|------------|----------------|
| CMake      | 3.26            |
| C++ compiler | C++20 with `<format>` (e.g. GCC 13+, Clang 17+, Visual Studio 2022) |
| Qt         | Qt 6.5+ |
| Conan      | 2.x *(recommended for dependency management)* |

**Platforms:** Linux, macOS, Windows.

aIDE's own dependencies (`fmt`, `spdlog`, `Catch2`) are managed automatically via [Conan 2](https://conan.io/) using the bundled `conan_provider.cmake`.

---

## Integration

The recommended way to consume aIDE is via CMake's `FetchContent`.

### Step 1 — Set up Conan (recommended)

aIDE needs `fmt` and `spdlog`. The easiest way to provide them is the `conan_provider.cmake` hook aIDE uses itself. Copy [`conan_provider.cmake`](conan_provider.cmake) into your project's root directory and reference it in your top-level `CMakeLists.txt` **before the `project()` call**:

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

Alternatively, provide `fmt` and `spdlog` through any other CMake-compatible package manager.

### Step 2 — Fetch and link aIDE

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

> **Note:** This README describes `main`. The last tagged version, `v0.3.1`, has an older, incompatible API and was still licensed under the GPLv3.

Tool Windows are off by default when you consume aIDE this way. See [Installation](docs/devdocs/getting-started/installation.md) for turning them on and for all consumer options.

---

## Usage

A minimal aIDE application:

```cpp
#include <QAction>
#include <QLabel>

#include <aide/aideconstants.hpp>
#include <aide/application.hpp>
#include <aide/mainwindowinterface.hpp>

using aide::constants::CONSTANTS;

int main(int argc, char* argv[])
{
    // Must be set before constructing Application
    aide::Application::setOrganizationName("MyCompany");
    aide::Application::setApplicationName("MyApp");
    aide::Application::setApplicationDisplayName("My Application");

    const aide::Application app(argc, argv);

    // Access the main window provided by aIDE
    app.mainWindow()->setCentralWidget(new QLabel("Hello from aIDE!"));

    // Extend an existing menu
    const auto actionRegistry = app.actionRegistry();

    auto* action =
        new QAction(QObject::tr("New Project..."), app.mainWindow().get());
    const auto actionId = CONSTANTS().MENU_FILE.addLevel("New Project");

    // Registered actions appear in the Keymap
    actionRegistry->registerAction(action, actionId);
    // Insert before the Settings action
    actionRegistry->addActionToMenu(CONSTANTS().MENU_FILE, actionId,
                                    CONSTANTS().FILE_SETTINGS);

    return aide::Application::exec();
}
```

To add a page to the settings dialog, subclass `aide::core::SettingsPage` and register it (see [Adding Settings Pages](docs/devdocs/core/settings/adding-settings-pages.md)):

```cpp
app.settingsPageRegistry().addPage(std::make_unique<MySettingsPage>(
    aide::HierarchicalId("My App")("Preferences"),
    aide::AideSettingsProvider::versionableSettings()));
```

A fully working example is available in the [`demo/`](demo/) directory.

### Key concepts

| Concept | Description |
|---------|-------------|
| `aide::Application` | Derives from `QApplication`; owns the main window, logger, settings, and action registry |
| `aide::ApplicationConfig` | Passed to `Application` at construction: feature toggles, help setup, Themes and style sheets |
| `aide::HierarchicalId` | Multi-level ID used to address actions and settings (e.g. `"Main Menu"/"File"/"New"`) |
| `aide::core::SettingsPageRegistry` | Holds the settings pages; reach it with `app.settingsPageRegistry()` and call `addPage()` to add your own and `removePage()` to remove one |
| `ActionRegistryInterface` | Look up menus and actions by `HierarchicalId`; register new actions for keybinding support |
| `LoggerInterface` | Inject into your components for structured, spdlog-backed logging |

---

## Building from Source

aIDE uses CMake presets for all build configurations.

### Prerequisites

- CMake 3.26+
- Conan 2.x (`pip install conan`)
- Clang (the `dev`, `client` and `ci-*` Unix presets select it), plus clang-tidy and cppcheck for the `dev` presets
- For Tool Windows, which every preset turns on: an installed `qtadvanceddocking-qt6`, or on Linux the Qt private GUI headers and libxcb headers to build it (see [Installation](docs/devdocs/getting-started/installation.md#tool-windows-component))
- Qt 6.5+

### Quick start (developer build)

```bash
# Configure, build, and test in one step
cmake --workflow --preset workflow-dev-unix-static-debug
```

### Step by step

```bash
cmake --preset dev-unix-static-debug
cmake --build --preset build-dev-unix-static-debug
ctest --preset test-dev-unix-static-debug
```

### Preset roles

| Role | Description |
|------|-------------|
| `client` | Plain build, no extra tooling |
| `dev` | Clang, warnings-as-errors, ASan + UBSan, coverage, clang-tidy, cppcheck |
| `ci-strict` | Clang, warnings-as-errors, sanitizers |
| `ci-static` | Clang, warnings-as-errors, clang-tidy, cppcheck |

Presets follow the naming pattern `{role}-{platform}-{linkage}-{build_type}`, e.g. `dev-unix-static-debug` or `client-windows-shared`.

### Running a single test

Tests use [Catch2 3.x](https://github.com/catchorg/Catch2):

```bash
./build/client-unix-static-debug/bin/ut.aide "test name or pattern"
./build/client-unix-static-debug/bin/ut.aide --list-tests
./build/client-unix-static-debug/bin/ut.aide "[tag]"
./build/client-unix-static-debug/bin/ut.aide.application   # tests that construct their own aide::Application
```

### Build options

The most useful CMake options. Presets set most of them; the Default column is what you get without a preset when aIDE is the top-level project. (Consumed through `FetchContent`, the developer options default to `OFF`.)

| Option | Default | In the presets | Description |
|---|---|---|---|
| `AIDE_ENABLE_DEMO` | `ON` | – | Build the demo application (top-level builds only) |
| `AIDE_ENABLE_TOOL_WINDOWS` | `OFF` | `ON` | Build the Tool Windows component (Qt-Advanced-Docking-System) |
| `AIDE_ALLOW_STATIC_QT` | `OFF` | – | Allow a static Qt |
| `AIDE_ALLOW_STATIC_ADS` | `OFF` | – | Allow a static Qt-Advanced-Docking-System |
| `AIDE_INSTALL_ADS` | `ON` for a Conan ADS, `OFF` for an installed one | – | Install the Qt-Advanced-Docking-System library with a shared aIDE |
| `AIDE_ENABLE_HARDENING` | `ON` | – | Enable compiler hardening flags |
| `AIDE_ENABLE_IPO` | `OFF` | `OFF` | Enable link-time optimization |
| `AIDE_WARNINGS_AS_ERRORS` | `ON` | `OFF` in `client`, `ON` in `dev` and `ci-strict`/`ci-static` | Treat warnings as errors |
| `AIDE_ENABLE_SANITIZER_ADDRESS` | platform-dependent | `ON` in `dev` and `ci-strict` | Enable AddressSanitizer |
| `AIDE_ENABLE_SANITIZER_UNDEFINED` | platform-dependent | `ON` in `dev` and `ci-strict` | Enable UndefinedBehaviorSanitizer |
| `AIDE_ENABLE_COVERAGE` | `OFF` | `ON` in `dev` | Enable coverage reporting |
| `AIDE_ENABLE_CLANG_TIDY` | `ON` | `ON` in `dev` and `ci-static` | Enable clang-tidy |
| `AIDE_ENABLE_CLANG_TIDY_CACHE` | `ON` | – | Cache clean clang-tidy results in `~/.cache/aide/ctcache` (`AIDE_CLANG_TIDY_CACHE_DIR`), shared by all git worktrees |
| `AIDE_ENABLE_CPPCHECK` | `ON` | `ON` in `dev` and `ci-static` | Enable cppcheck |
| `AIDE_ENABLE_CACHE` | `ON` | `ON` | Enable ccache |

---

## License

aIDE is licensed under the **[MIT License](LICENSE)**.

> **Note on Qt:** aIDE links against Qt, which is available under the LGPLv3 (or a commercial license). To comply with the LGPL, link Qt **dynamically** (as shared libraries) so end users can replace the Qt libraries in your distributed application. aIDE's build refuses a static Qt by default; set `AIDE_ALLOW_STATIC_QT=ON` only if you hold a commercial Qt license or otherwise meet the LGPL relinking requirements.

> **Note on Qt-Advanced-Docking-System:** the optional Tool Windows component (`AIDE_ENABLE_TOOL_WINDOWS`) uses [Qt-Advanced-Docking-System](https://github.com/githubuser0xFFFF/Qt-Advanced-Docking-System) (ADS), which is licensed under the LGPL-2.1. Builds without the component never fetch or link ADS. With it, link ADS **dynamically**, as for Qt: aIDE's build refuses a static ADS by default; set `AIDE_ALLOW_STATIC_ADS=ON` only if you meet the LGPL relinking requirements.

aIDE includes third-party open-source libraries under their own licenses. See [3rd-party-licenses.md](3rd-party-licenses.md) for details.

---

## Contributing

See the [contributing docs](CONTRIBUTING.md) for more information.

---

## Contributors ✨

This project follows the [all-contributors](https://github.com/all-contributors/all-contributors) specification. Contributions of any kind are welcome.

See the full list of [contributors](Contributors.md).
