# CLAUDE.md

Guidance for Claude Code in this repository.

## Project Overview

**aIDE** — C++20/Qt6 (min 6.5) framework library for Qt desktop apps. Provides action registry, settings management, key binding UI, themes, notifications, Tool Windows, End-User Help, logging infrastructure. Client applications embed it as a CMake dependency and construct an `aide::Application`, optionally with an `ApplicationConfig`.

## Build System

CMake 3.26+ with presets (`CMakePresets.json`) + Conan 2 (`conanfile.py`), invoked automatically via `conan_provider.cmake`.

Preset naming: `{role}-{platform}-{linkage}-{build-type}`

| Role | What it enables |
|------|----------------|
| `client` | Plain build, no extras |
| `dev` | clang, warnings-as-errors, sanitizers (ASAN+UBSAN), coverage, clang-tidy, cppcheck |
| `ci-strict` | clang (MSVC `cl` on Windows), warnings-as-errors, sanitizers |
| `ci-static` | clang, warnings-as-errors, clang-tidy, cppcheck |

```bash
# Verify every change with this: clang-tidy on changed files first, then the
# ci-strict preset build + tests; prints only errors and the test summary.
# --full builds the slow dev preset instead (clang-tidy + cppcheck on every
# affected file); CI covers that, so use it only to reproduce a CI finding
tools/verify.sh [--full] [base-ref]

# The dev preset step by step:
cmake --preset dev-unix-static-debug
cmake --build --preset build-dev-unix-static-debug
ctest --preset test-dev-unix-static-debug

# Minimal build without tooling (faster iteration):
cmake --preset client-unix-static-debug
cmake --build --preset build-client-unix-static-debug
ctest --preset test-client-unix-static-debug
```

Build output: `build/<preset-name>/`.

Tool Windows build component: `AIDE_ENABLE_TOOL_WINDOWS` (default `OFF`; `ON` in every preset via the hidden `base` preset). `conan_provider.cmake` then uses an installed `qtadvanceddocking-qt6` if a probe configure finds one; otherwise it exports `conan/recipes/qt-advanced-docking-system` (ADS built against the system Qt; Linux needs Qt private GUI headers and libxcb headers) and sets the `tool_windows` option of `conanfile.py`. ADS code lives only in `aide/src/gui/toolwindows/` (ADR 0003).

Crash handler build component: `AIDE_ENABLE_CRASH_HANDLER` (same defaults). `conan_provider.cmake` exports `conan/recipes/sentry-crashpad` and sets the `crash_handler` option of `conanfile.py`. Crashpad code and the Crash Reporter live only in `aide/src/crashhandler/` (ADR 0008). The crash handler is off in sanitizer builds, so `tools/verify.sh` skips the test with a real Crash; run it with a `client` preset: `ut.aide "A Crash*"`.

### Run a single test

Catch2 3.x. Tests live in `tests/ut/`, which mirrors `aide/src/` (`core/`, `gui/`, …); `[Application]` tests are in `application/`, shared doubles (`Mock*`, `Spy*`) in `doubles/`, fixtures, guards and the `main()`s in `support/`. Add new files to `tests/ut/CMakeLists.txt`. Binaries in `bin/` inside the build dir: `ut.aide` for most tests, `ut.aide.application` for `[Application]` tests (each constructs its own `aide::Application`), `ut.aide.plugins` for real plugin libraries (`*-shared-*` presets only, so `tools/verify.sh` doesn't run it):

```bash
./build/client-unix-static-debug/bin/ut.aide "test name or pattern"
./build/client-unix-static-debug/bin/ut.aide --list-tests        # list all
./build/client-unix-static-debug/bin/ut.aide "[tag]"             # by tag
./build/client-unix-static-debug/bin/ut.aide.application         # [Application] tests
```

### Formatting & linting

Pre-commit hooks enforce formatting (`.clang-format`, `.clang-tidy`, `.gersemirc`):

```bash
pre-commit run --all-files          # all hooks
pre-commit run clang-format         # C++ formatting only
pre-commit run gersemi              # CMake formatting only
```

clang-tidy/cppcheck run at build time in `dev`/`ci-static` presets; `tools/verify.sh` runs clang-tidy on the changed files only, `--full` runs both.

## Architecture

```
Application  ←  client entry point (derives from QApplication, takes an ApplicationConfig)
    └── ApplicationBuilder  (internal: creates, wires and owns logger, settings, main window, …)
         ├── core/   (business logic; use cases reach the GUI through view interfaces)
         │    ├── UseCase classes  (ShowKeymap, ShowSettingsDialog, …)
         │    ├── ActionRegistry   (maps HierarchicalId → QAction)
         │    ├── Settings         (QSettings wrapper behind SettingsInterface)
         │    └── HierarchicalId   (dot-separated ID system for actions/settings, e.g. "aide.file.open")
         ├── gui/    (Qt widgets and dialogs)
         │    ├── MainWindow
         │    ├── settings/  (SettingsDialog + page tree model + KeymapTreeModel)
         │    └── widgets/   (SearchLineEdit, AideTreeView, AideTableView, …)
         └── logger/ (spdlog-based, implements LoggerInterface)
```

Key interfaces (`aide/src/include/aide/`): `LoggerInterface`, `SettingsInterface`, `ActionRegistryInterface`, `MenuContainerInterface`, `TranslatorInterface` — decouple core/gui from concrete Qt/spdlog dependencies for testability.

`demo/` is a runnable example app — reference for `Application` / `ApplicationConfig` usage (`demo/src/demosetup.cpp`).

## Conventions

- C++20 throughout; no exceptions in public API (Qt signal/slot style error handling).
- Conventional Commits (`feat:`, `fix:`, `ci:`, `chore:`, …) — enforced by pre-commit hook.
- Single branch: all work lands on `main` (via PRs); release-please (`release-please-config.json` + `.release-please-manifest.json`) opens release PRs from it.

## Common pitfalls

- **Magic numbers** (`dev`/`ci-static`): `readability-magic-numbers` is an error — extract all numeric literals (including e.g. `QColor(220, 235, 255)`) to named `constexpr`.
- **cppcheck virtualCallInConstructor**: calling a virtual (e.g. `reset()`) from a ctor is flagged — extract a private non-virtual helper (e.g. `syncToModel()`) called by both.
- **Translations**: the build's lupdate adds each new `tr()` string to the shipped `.ts` files (listed in `aide/src/gui/CMakeLists.txt`) as `type="unfinished"`. Translate them in the same change, for every shipped language; `aide_en.ts` takes an empty finished `<translation></translation>`.
- **clang-format rewrites on commit**: if `git commit` fails this way, the hook already fixed the file — `git add` it and re-commit. Never `--no-verify`.
- **Catch2 cognitive complexity**: clang-tidy caps it (~25) — split deep `SECTION` nesting into separate `TEST_CASE`s.
- **Qt icon theme layout**: `QIcon::fromTheme()` needs `<qrc-prefix>/<theme-name>/index.theme` and `<qrc-prefix>/<theme-name>/scalable/<category>/<icon-name>.svg`, prefix matching `QIcon::setThemeSearchPaths()`.
- **SettingsPageRegistry is instance-based**, not a singleton — access via `app.settingsPageRegistry()`; no `deleteAllPages()`, lifetime is tied to `ApplicationBuilder`.

## Agent skills

- **Issue tracker**: mrpilot2/aide GitHub Issues via `gh` CLI; external PRs are not a triage surface. See `docs/agents/issue-tracker.md`.
- **Triage labels**: `needs-triage`, `needs-info`, `ready-for-agent`, `ready-for-human`, `wontfix`. See `docs/agents/triage-labels.md`.
- **Domain docs**: single-context layout (`GLOSSARY.md` + `docs/adr/` at repo root). See `docs/agents/domain.md`.
