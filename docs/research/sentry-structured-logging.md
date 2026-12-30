# Structured logging with Sentry in aIDE: effort and required changes

Date: 2026-12-07
Question (maintainer): "How much effort is it to get structured logging with Sentry into aide? What needs to be changed?"

## TL;DR

- **Minimal path, about 3 to 5 days:** an optional `AIDE_ENABLE_SENTRY` build component that adds a Sentry spdlog sink next to the existing `QtLogSink`. The consumer supplies the DSN through `ApplicationConfig`, uploads stay off until a consent call, and Sentry is initialised and closed with `Application`. This sends every existing aIDE log record to Sentry Logs with level, logger name, thread and (for macro logs) source location as attributes. **No change to `LoggerInterface` or to any call site is needed.**
- **Full path, about 2.5 to 4 weeks on top:** a real structured-field API (key/value attributes and message template) on `LoggerInterface`, crash reporting with an out-of-process handler that has to ship with the app, a consent settings page translated into 7 languages, breadcrumbs, packaging, CI and sanitizer handling, and an ADR.
- **Biggest blockers and risks:**
  1. ConanCenter only has sentry-native **0.16.8**. There the Logs API is still `SENTRY_EXPERIMENTAL_API`, and stable needs **0.17.0+**. That means a local recipe, the same pattern as ADS.
  2. The ConanCenter `qt` option pulls in Conan's Qt, which conflicts with aIDE's system Qt.
  3. A crash backend (crashpad) clashes with the ASAN/UBSAN `dev` presets.
  4. `LoggerInterface` formats messages before the virtual call, so the message template and arguments are lost by the time a sink sees them.
  5. sentry-native is in its 1.0.0 beta right now, so more breaking API changes are likely.

---

## 1. What aIDE has today

### 1.1 Logger architecture

- **The public interface is `aide::LoggerInterface`** (`aide/src/include/aide/loggerinterface.hpp:23-88`; CLAUDE.md says `aide/include/aide/`, but the actual path is `aide/src/include/aide/`).
  - Its templated `trace…critical(std::format_string<Args...>, Args&&...)` methods (`:28-63`) **format eagerly with `std::format`** (`:70-75`) and hand only a `std::string_view` to private pure virtuals `doLogTrace…doLogCritical` (`:77-87`).
  - There is no place for key/value fields, and the format template and arguments are gone once the string is formatted.
  - `flush()` and `setLevel()` are the only other virtuals (`:65-67`).
- **The concrete `aide::Logger` wraps two spdlog loggers** (`aide/src/logger/logger.hpp:47-89`, `aide/src/logger/logger.cpp`). One is the interface logger and the other is `<name>_macro` for the `AIDE_LOG_*` macros.
  - Each gets a console sink (debug builds only), a rotating file sink, and any `additionalSinks` passed in (`logger.cpp:34-62`, `:81-99`).
  - Both loggers are synchronous `spdlog::logger`s registered in spdlog's registry (`logger.cpp:41-61`, `:70-80`).
- **`LoggerFactory` creates every aIDE logger** and attaches one process-wide `QtLogSink` to each through `additionalSinks` (`aide/src/core/loggerfactory.cpp:37-62`, header `aide/src/include/aide/logger/loggerfactory.hpp:21-50`).
  - **This is the natural hook for a Sentry sink:** one more entry in the `std::vector{logSink().spdlogSink()}` at `loggerfactory.cpp:44-46` and `:54-55`.
- **`QtLogSink` is an in-repo precedent for a custom spdlog sink** (`aide/src/core/qtlogsink.cpp:49-103`, `aide/src/include/aide/logger/qtlogsink.hpp`).
  - It derives `spdlog::sinks::sink` directly, maps the spdlog level to `LogLevel` (`:16-36`), and reads `msg.payload`, `msg.logger_name` and `msg.time`.
  - It survives its owner through a detachable backend. A Sentry sink can copy this structure almost line for line.
- **Macro logging** (`aide/src/include/aide/logger/log_helper_macros.hpp`) goes straight to `SPDLOG_LOGGER_*`. It carries `source_loc` (file, line, function) into `log_msg.source`, which the interface path does not.
- **AideLogger links spdlog and fmt publicly** (`aide/src/logger/CMakeLists.txt:26-28`). The compile-time level is `SPDLOG_ACTIVE_LEVEL` (`:36-55`).
- **The developer docs already call the system "structured"** (`docs/devdocs/core/logging.md:3`). In practice that means leveled and named; records are plain formatted strings (`logging.md:56`: "All methods accept `std::format`-style format strings.").

### 1.2 Lifecycle and wiring

- `Application` derives from `QApplication` (`aide/src/include/aide/application.hpp:42`). Its constructor (`aide/src/application.cpp:24-51`) installs settings, then builds `ApplicationBuilder`.
- `ApplicationBuilder` creates the application logger as a default member initialiser, `m_logger{ApplicationBuilder::setupLogger()}` (`aide/src/applicationbuilder.hpp:60`), and injects it into use cases and widgets (`aide/src/applicationbuilder.cpp:22-57`).
- **`Application` has no user-declared destructor** (`application.hpp:42-125`). Loggers live in a function-static map until static destruction (`loggerfactory.cpp:19-23`).
  - So there is currently no explicit "end of application" hook for `sentry_close()`.
- **`ApplicationConfig` is a pImpl value type with a `Feature` enum and `isAvailable()`** for build-dependent features (`aide/src/include/aide/applicationconfig.hpp:46-77`).
  - Today only `Feature::ToolWindows` depends on the build: `aide/src/applicationconfig.cpp:14-15` checks `AIDE_HAS_TOOL_WINDOWS`.
  - A `Feature::CrashAndLogReporting` (name to be decided) plus DSN, release and environment setters fit this design ("growing the configuration is an additive enum value plus a default-table entry", `applicationconfig.hpp:33-35`).

### 1.3 Call sites

Counted with grep over `aide/src` and `demo/src` on commit `c297533a`:

| Kind | Count | Where |
|---|---|---|
| `LoggerInterface` calls (`m_logger->warn(...)` and the like) | about 31 in 10 files, none in `demo/src` | `toolwindowmanager.cpp` (5), `actionregistry.cpp` (5), `mainwindow.cpp`, `applicationtranslator.cpp`, `showhelpusecase.cpp`, `showloginfilemanagerusecase.cpp`, `showsettingsdialog.cpp`, `aboutaideusecase.cpp` (3 each), `reportbugusecase.cpp` (2), `loggerfactory.cpp` (1) |
| `AIDE_LOG_*` macro calls | 5 | `applicationconfig.cpp:53,76`, `aideconstants.hpp:52`, `commonsettingskeys.hpp:55`, `helptopicid.cpp:26` |
| Direct `spdlog::` calls | 0 | none |

- By level, the `LoggerInterface` calls are mostly `warn` (15) and `trace` (9), with a few `debug`, `info`, `error` and `critical`.
- All of them use positional `{}` format strings, for example `showhelpusecase.cpp:85` `m_logger->warn("Could not open the browser to show help at {}", urlString);`.
- **The volume is small.** Migrating every call site to a key/value API is optional and cheap (about 36 sites).
- **Test doubles implement `LoggerInterface`:** `tests/ut/nulllogger.hpp` and `tests/ut/recordinglogger.hpp`. Both must change if the virtual interface changes.

### 1.4 Dependency and optional-component precedent (ADR 0003)

- **ADR 0003** (`docs/adr/0003-ads-optional-and-linked-dynamically.md`) makes ADS a separate, opt-in build component and keeps it out of public headers. Only a `gui/` adapter talks to it.
- **CMake option:** `AIDE_ENABLE_TOOL_WINDOWS` is declared before the first `find_package` so that `conan_provider.cmake` can read it (`aide/CMakeLists.txt:34-51`). It is turned on in the hidden `base` preset (`CMakePresets.json:41`).
- **Conan option:** `conanfile.py:16-31` declares the `tool_windows` option and conditionally requires `qt-advanced-docking-system/5.1.1@aide/system-qt`, a **local recipe** (`conan/recipes/qt-advanced-docking-system/conanfile.py`, 101 lines).
  - `conan_provider.cmake:475-568` probes for an installed package. Otherwise it runs `conan export` on the local recipe and passes `-o &:tool_windows=True`.
- **Compile definition:** the GUI target adds `AIDE_HAS_TOOL_WINDOWS` only when the component is on (`aide/src/gui/CMakeLists.txt:92-101`).
- **Third-party licenses** are registered through `add_license_dependency(...)` (`aide/dependencies/CMakeLists.txt:9-105`).
- **Qt** is the system Qt through `find_package(Qt6 6.5 ...)` and must be shared unless `AIDE_ALLOW_STATIC_QT` is set (`aide/dependencies/Qt.cmake:1-19`).
- **Presets:** the `dev` presets turn on ASAN+UBSAN through the `sanitizers` preset (`CMakePresets.json:116-119`). There are static and shared variants of every role (`CMakePresets.json:97-103`, `:170-211`).
- **Translations:** 7 shipped `.ts` files (`aide/src/gui/CMakeLists.txt:15-21`).
- **aIDE is at version 0.3.1** (`.release-please-manifest.json`), so a source or ABI break of `LoggerInterface` is acceptable under semver for 0.x.

---

## 2. What Sentry offers (primary sources)

Sources pinned: sentry-native `master` @ `b23136e0b70d` (2026-12-04), which is release 0.17.7 plus unreleased changes; conan-center-index `master` @ `089051d57770` (2026-12-07); spdlog `v1.x` and tag `v1.17.0` (the version aIDE uses, `conanfile.py:28`).

### 2.1 sentry-native versions and the Logs API timeline

All dates and versions below are from the CHANGELOG (https://github.com/getsentry/sentry-native/blob/master/CHANGELOG.md):

| Version | What changed for Logs |
|---|---|
| 0.11.1 | "Add support for structured logs. It is currently experimental, and one can enable it by setting `sentry_options_set_enable_logs` … capture a log using `sentry_log_info()` … filtered by setting the `before_send_log` hook." The Native Logs docs also give 0.11.1 as the minimum: https://docs.sentry.io/platforms/native/logs/ |
| 0.12.0 | "Add logs flush on crash. This is not available for macOS with the `crashpad` backend." |
| 0.12.2 | Per-log custom attributes (`logs_with_attributes`), global attributes, and logs flushed on `sentry_flush()`. |
| 0.13.2 | `sentry_log()` for plain-string messages, and the **experimental** `native` crash backend ("fully compatible with TSAN and ASAN sanitizers"). |
| 0.13.9 / 0.14.0 | Structured logs **enabled by default** (opt-out via `enable_logs=false`). |
| 0.16.x | The `enable_logs` option deprecated and made a no-op. |
| **0.17.0** | "**Promote structured logs and metrics APIs to stable.**" Removes `sentry_options_get/set_enable_logs` ("Use `sentry_options_set_before_send_log` … to filter logs"). Other breaking changes: attachment API, `before_send` hint type, `on_crash` signature. |
| 0.17.7 | Latest stable, released 2026-11-24. |
| 1.0.0-beta.1 / beta.2 | Released 2026-11-09 and 2026-11-24 (GitHub releases API), so a 1.0 with possible further breaks is imminent. |

### 2.2 Logs API (master `include/sentry.h`)

- **`sentry_log_trace/debug/info/warn/error/fatal(const char *message, ...)`** use printf-style formats (`sentry.h:3286-3291`). They are "lossy when enqueueing a log fails" and "Minimally blocks the client" (`:3250-3252`).
- **`sentry_log(sentry_level_t level, const char *body, sentry_value_t attributes)`** (`:3304-3305`) "does NOT interpret the body as a printf format string … safe for user-provided text" (`:3296-3299`).
  - **This is the right call for an spdlog sink**, because `log_msg.payload` is already formatted and may contain `%`.
- **`sentry_scope_capture_log(scope, level, body, attributes)`** (`:3315-3316`) applies scope attributes and trace. Resolution order: "`attributes` > `scope` > global scope".
- **Return value `log_return_value_t`:** `SUCCESS`/`DISCARD`/`FAILED`/`DISABLED`, where "Disabled means the SDK was not initialized" (`:3242-3254`).
  - **This is why the sink can be attached unconditionally:** before `sentry_init` and after `sentry_close` it is a no-op.
- **Attributes:**
  - Values are created with `sentry_value_new_attribute(value, unit)`, where the value is a bool, int, double, string or a homogeneous list (`:400-415`).
  - Global ones are set with `sentry_set_attribute` / `sentry_scope_set_attribute` (`:2911-2925`).
  - `sentry_options_set_logs_with_attributes` lets `sentry_log_X` take an attributes object as its first vararg; it is "Disabled by default" (`:3207-3218`).
- **`before_send_log`** (`:3323-3337`) is a callback that can modify a log or drop it.
- **Default log attributes** (https://docs.sentry.io/platforms/native/logs/):
  - environment, release, SDK name and version;
  - "Message template: the template string and its parameters, for parameterized logs" (only when logging through `sentry_log_X` with a format);
  - the user ID always, plus username and email when set.
- **0.16.8 vs 0.17.x:** in 0.16.8 the same functions exist but are marked `SENTRY_EXPERIMENTAL_API`, for example `sentry_log` at `sentry.h:3183` and `sentry_options_set_enable_logs` at `:3041` (https://raw.githubusercontent.com/getsentry/sentry-native/0.16.8/include/sentry.h).

### 2.3 Lifecycle, consent, configuration

- **Minimal usage:** `sentry_options_new` → `sentry_options_set_dsn` → `sentry_init` … `sentry_close()` (README "Runtime Configuration", https://github.com/getsentry/sentry-native/blob/master/README.md).
  - `sentry_shutdown` is deprecated in favour of `sentry_close` (`sentry.h:2574-2582`).
- **The Qt guide** (https://docs.sentry.io/platforms/native/guides/qt/) calls `sentry_init` **before** constructing `QApplication` and closes through `qScopeGuard([]{ sentry_close(); })`.
  - It says "Configuration should happen as early as possible" and "Calling `sentry_close()` before exiting the application is critical."
  - aIDE's `Application` *is* the `QApplication`, so in-library init can only run in the `Application` constructor body, after the base has been constructed. An optional static helper could let consumers start earlier (see open question 4).
- **Database path:** "recommended to set an explicit absolute path corresponding to the application's cache directory … Sentry should be given its own directory … the SDK will enumerate and possibly delete files in that directory." When it is not set, `.sentry-native` in the current working directory is used (README).
  - aIDE already resolves `QStandardPaths::CacheLocation` for its log file (`loggerfactory.cpp:69-88`) and can derive `<cache>/sentry` the same way.
- **Consent:**
  - `sentry_options_set_require_user_consent`: "disables uploads until the user has given the consent", and with `cache_keep`/`http_retry` envelopes are cached instead of discarded (`sentry.h:1959-1972`).
  - Runtime calls: `sentry_user_consent_give/revoke/reset/get` (`:2620-2645`).
- **Options** (https://docs.sentry.io/platforms/native/configuration/options/):
  - DSN falls back to `SENTRY_DSN`, release to `SENTRY_RELEASE`, and environment defaults to `production`.
  - `debug` defaults to "`false`, except in debug builds".
  - `max_breadcrumbs` defaults to 100 and `shutdown_timeout` to 2000 ms.
- **Default data collected:** device and OS information is sent by default. For crashpad and breakpad, thread stacks are captured but "dropped after processing" (https://docs.sentry.io/platforms/native/data-management/data-collected/).
  - The SDK also persists an installation ID that is the default `user.id`: CHANGELOG 0.17.2, "Restore the installation ID as the default `user.id`", and 0.17.3.
- **Internal SDK diagnostics** can be redirected with `sentry_options_set_logger(opts, func, userdata)` (`sentry.h:1910-1924`) into aIDE's logger. This needs a re-entrancy guard (see section 5).

### 2.4 Crash backends and the handler binary

From the README "Compile-Time Options" and "Build Targets", and https://docs.sentry.io/platforms/native/advanced-usage/backend-tradeoffs/:

| Backend | How it works | What has to ship | Notes |
|---|---|---|---|
| `crashpad` | Out of process; default on Windows, Linux and macOS | `crashpad_handler` executable "installed along with the project's executable" | Poor fit for Flatpak or Snap (no `ptrace`) and the macOS App Store; no crash hooks on macOS; no logs flush on crash on macOS (CHANGELOG 0.12.0) |
| `native` | Out of process, through the `sentry-crash` daemon | `sentry-crash` executable | "compatible with TSAN and ASAN"; introduced as **experimental** in 0.13.2. The master README no longer labels it experimental, but that should be checked before relying on it. |
| `breakpad` | In process | Library only | Upload happens at the next start |
| `inproc` | In process | Library only | Captures the crashing thread only; upload at the next start |
| `none` | No crash handling | Nothing | "primarily used for tests" |

- `sentry_options_set_handler_path`: by default the handler is looked up "in the same directory as the running executable. It is recommended to set this as an explicit absolute path" (README).
- `SENTRY_INTEGRATION_QT` "turns Qt log messages into breadcrumbs" (README). Per the Qt guide it hooks `qDebug/qInfo/qWarning/qCritical/qFatal` and chains to any earlier message handler. It does **not** see spdlog records.
- `SENTRY_BUILD_SHARED_LIBS` defaults to ON. A static sentry needs `SENTRY_BUILD_STATIC 1` defined before including `sentry.h` (README).

### 2.5 ConanCenter recipe

From https://github.com/conan-io/conan-center-index/tree/master/recipes/sentry-native:

- **Versions:** `config.yml` lists **only `0.16.8`**. The latest stable upstream is 0.17.7, so the stable Logs API (0.17.0+) is not on ConanCenter.
- **Options and defaults:** `all/conanfile.py:32-50`, `:80-109`:
  - `shared` defaults to False.
  - `backend` is one of `none|inproc|crashpad|breakpad|native`. The default becomes `crashpad` on Windows, macOS and Linux.
  - `transport` is one of `none|curl|winhttp|custom`. The default is `winhttp` on Windows and `curl` elsewhere.
  - `qt` defaults to False. `with_crashpad` is `google|sentry`, and `crashpad_with_tls` is `openssl`.
- **Transitive requirements** (`:115-130`):
  - `libcurl` for the curl transport;
  - `zlib` and `openssl` for crashpad;
  - `libunwind` on Linux;
  - and **`qt/[>=5.15.16 <7]` when `qt=True`.** That is Conan's Qt, which conflicts with aIDE's system Qt (`aide/dependencies/Qt.cmake`). It is the same problem that led to the local ADS recipe.
- **What the package provides:** the CMake target `sentry::sentry`, which adds `SENTRY_BUILD_STATIC` automatically when the package is static (`:186-209`), and a `crashpad::handler` component (`:293-300`). `package()` runs `cmake.install()`, so the `crashpad_handler` executable lands in the package's `bin/`.

### 2.6 spdlog

- **Custom sinks:** `spdlog::sinks::base_sink<Mutex>` with `sink_it_()` and `flush_()`; "locking is taken care of in this class" (https://github.com/gabime/spdlog/blob/v1.17.0/include/spdlog/sinks/base_sink.h). aIDE's `QtLogSink` derives `spdlog::sinks::sink` directly instead.
- **What a sink sees** (`include/spdlog/details/log_msg.h` @ v1.17.0): `logger_name`, `level`, `time`, `thread_id`, `source` (`source_loc`), and `payload`, the already formatted text.
  - **There is no format template, no argument list and no key/value field.**
- **The only native key/value mechanism is MDC** (`include/spdlog/mdc.h` @ v1.17.0): "a simple map of key->string values stored in thread local storage … Not supported in async mode". It is printed with the `%&` pattern flag (README "Mapped Diagnostic Context").
  - aIDE's loggers are synchronous, so a sink running on the logging thread *can* read `spdlog::mdc::get_context()` and forward the entries as Sentry attributes.
  - Values are strings only.
- **No official Sentry sink:** neither spdlog nor sentry-native ships one. There is no mention of spdlog in sentry-native's README or CHANGELOG.

---

## 3. What has to change

### 3.1 Minimal path: "existing logs flow to Sentry Logs", about 3 to 5 days

| # | Change | Where | Size |
|---|---|---|---|
| 1 | Build component `AIDE_ENABLE_SENTRY` (default OFF), with `add_feature_info`, declared before `find_package` like ToolWindows. Decide whether the hidden `base` preset turns it ON (ToolWindows is ON there; `CMakePresets.json:41`). | `aide/CMakeLists.txt:34-51`, `CMakePresets.json` | ~20 lines |
| 2 | Conan option `sentry` plus `self.requires("sentry-native/…")` and options: `transport` default, `backend=none` for the minimal path (no handler binary, no sanitizer clash), `qt=False`. Forward the option from CMake. | `conanfile.py:16-31`, `conan_provider.cmake` (new `aide_conan_sentry_args` modelled on `:520-568`) | ~40 lines |
| 2a | **If the stable Logs API (0.17.x) is wanted, which is recommended:** a local recipe `conan/recipes/sentry-native` at 0.17.7, exported under `@aide/…` like ADS (`conanfile.py:4-7`). Starting point: copy the ConanCenter recipe and bump `conandata.yml`; 0.17.0 has no build-system breaking change in the CHANGELOG. | `conan/recipes/sentry-native/` | ~0.5 to 1 day including CI on 3 OSes |
| 3 | `SentryLogSink`: an spdlog sink that maps the level to `sentry_level_t` and calls `sentry_log(level, payload, attrs)`. Attributes: `logger.name`, `thread.id`, `code.file.path`/`code.line.number`/`code.function.name` when `msg.source` is set (macro path only), and optionally the `spdlog::mdc` entries. Plain `sentry_log`, never `sentry_log_X`, because the payload is pre-formatted and may contain `%`. Keep a minimum-level filter, defaulting to Info or Warn, so that trace spam is not uploaded. Copy the `QtLogSink::Backend` structure (`qtlogsink.cpp:49-103`). Private: no `sentry.h` in a public header (ADR 0003 rule). | new `aide/src/logger/sentrylogsink.{hpp,cpp}` or a new `AideSentry` target | ~120 to 200 LOC |
| 4 | Attach the sink in `LoggerFactory::setupLogger` next to `logSink().spdlogSink()`. It can be attached unconditionally in Sentry builds, because `sentry_log` returns `DISABLED` before init. | `loggerfactory.cpp:44-46`, `:54-55` | ~10 lines |
| 5 | Configuration: `ApplicationConfig::setSentryDsn(...)`, `setRelease`/`setEnvironment` (or derive the release from `QApplication::applicationVersion()`), plus `Feature::SentryReporting` with `isAvailable()` tied to an `AIDE_HAS_SENTRY` definition. **The consumer owns the DSN;** aIDE must not hard-code one. | `applicationconfig.hpp:46-77`, `applicationconfig.cpp:14-15` | ~60 LOC |
| 6 | Lifecycle: `sentry_init` in the `Application` constructor (`application.cpp:24-51`), after the organisation check so `QStandardPaths` gives `<CacheLocation>/sentry` for `database_path`. Set `require_user_consent=1` and call `sentry_user_consent_give()` only when the consumer (or later a settings page) says so. Add `~Application()` (or an RAII member in `ApplicationBuilder`, destroyed first) that calls `flush()` on the loggers and then `sentry_close()`. | `application.{hpp,cpp}`, `applicationbuilder.hpp` | ~60 LOC |
| 7 | Tests. Unit: the sink against a thin seam (a function-pointer or "SentryClient" interface) so that `ut.aide` never touches the network. Integration: one `[Application]` test with `sentry_transport_new` and `sentry_options_set_transport` (`sentry.h:1035`, `:1535`) capturing envelopes in memory, asserting a log with the expected attributes; this needs `transport` other than `none` or a custom transport. Run with `backend=none` in all presets. | `tests/ut/` | ~150 to 250 LOC |
| 8 | Docs and licence: a "Sentry" section in `docs/devdocs/core/logging.md`; `add_license_dependency` for sentry-native (MIT) plus transitive dependencies (libcurl, and on Linux libunwind); short ADR 0004 "Sentry is an optional build component, consumer-owned DSN, opt-in uploads". | `docs/`, `aide/dependencies/CMakeLists.txt` | ~0.5 day |

The minimal path does **not** need any change to `LoggerInterface`, to the about 36 call sites, to `NullLogger`/`RecordingLogger`, or to the translations.

### 3.2 Full path: about 2.5 to 4 weeks on top of the minimal path

1. **Structured fields on `LoggerInterface`** (3 to 5 days)
   - Today the template is lost at `loggerinterface.hpp:31` and following, and the virtual only takes a `string_view` (`:77-87`).
   - Options:
     - **(a) MDC-style scoped context, no interface break.** A small RAII `aide::LogContext ctx{{"tool_window", id}};` wrapping `spdlog::mdc`, which the Sentry sink, and with `%&` the file sink, picks up. Cheapest; the values are strings only and thread-local.
     - **(b) Per-call attributes.** Change the virtuals to take a `LogEvent { level, std::string_view templ, std::string formatted, std::vector<Attribute> attrs, std::source_location loc }`. Add overloads such as `log->warn(aide::fields({{"url", url}}), "Could not open {}", url)`, and give the call sites `std::source_location` for free.
       - This breaks `LoggerInterface` and its two test doubles. The ABI break is acceptable at 0.3.1.
       - It lets the Sentry sink send `sentry.message.template` and `sentry.message.parameter.N` so Sentry can group by template.
       - Passing the record to spdlog would need a side channel, because `log_msg` has no extra field. Either use the thread-local MDC around the `m_logger->log()` call, or have `Logger` call the Sentry client directly for the attribute part.
   - Migrating the about 36 existing call sites is optional (≈0.5 to 1 day).
2. **Crash reporting** (4 to 7 days)
   - Choose the backend per platform: `crashpad` as the documented default, or `native` for ASAN compatibility.
   - Install `crashpad_handler`/`sentry-crash` through `aide/packaging` and the demo, and set `handler_path` explicitly from `QCoreApplication::applicationDirPath()`.
   - Upload debug symbols (sentry-cli; outside the C++ code).
   - Check macOS App Sandbox and notarisation, Flatpak and Snap.
   - Keep `backend=none` (or `native`) in the `dev`/`ci-strict` sanitizer presets.
3. **Consent and privacy UI** (3 to 5 days)
   - A settings page in the existing `SettingsPageRegistry` (for example "Privacy / Error Reporting") with a checkbox and an explanation, persisted in unversionable settings. It drives `sentry_user_consent_give/revoke`.
   - Optionally a first-run prompt, and a `before_send_log` scrubber (paths in log messages contain the user's home directory, for example `loggerfactory.cpp:49` logs the log-file path).
   - Every new `tr()` string must be translated in all 7 `.ts` files (`aide/src/gui/CMakeLists.txt:15-21`; CLAUDE.md "Translations").
4. **Breadcrumbs and Qt messages** (1 to 2 days)
   - Have the sink also add a `sentry_value_new_breadcrumb` (`sentry.h:656`) for records at or above Info, so crash events carry the recent log trail.
   - For `qDebug` and similar: either enable `SENTRY_INTEGRATION_QT` in the **local** recipe against the system Qt (the ConanCenter `qt=True` would pull Conan Qt), or install aIDE's own Qt message handler that forwards to spdlog and so to the sink.
5. **Sentry SDK diagnostics into aIDE logs** (0.5 day): `sentry_options_set_logger` to an aIDE logger that is **not** attached to the Sentry sink, or behind a thread-local re-entrancy guard, to avoid a feedback loop.
6. **CI matrix** (1 to 2 days): build `AIDE_ENABLE_SENTRY=ON` on Linux and Windows, static and shared, and check that sanitizer presets still pass.

---

## 4. Effort summary

| Scope | Estimate | Main uncertainty |
|---|---|---|
| Minimal (ConanCenter 0.16.8, experimental API, `backend=none`, sink plus init/close plus config plus tests plus docs/ADR) | **3 to 4 days** | Experimental API on 0.16.8, then rework when moving to 0.17+ |
| Minimal with a local 0.17.7 recipe (stable API) | **4 to 5 days** | The recipe and the curl/openssl transitive build on Windows and macOS |
| + structured-field API (MDC variant) | +1 to 2 days | |
| + structured-field API (`LogEvent` variant, template and parameters) | +3 to 5 days | Interface break; `std::format_string::get()` availability |
| + crash reporting with handler deployment | +4 to 7 days | Packaging per OS, symbols, sandboxes |
| + consent UI with translations | +3 to 5 days | Wording and legal review |
| **Full** | **≈ 3 to 5 weeks total** | |

---

## 5. Open questions and risks

1. **Version pinning versus 1.0.** ConanCenter is on 0.16.8 (experimental Logs API). 0.17.0 broke `before_send`, `on_crash` and the attachment APIs, and 1.0.0 is in beta (beta.2 on 2026-11-24).
   - Recommendation: a local recipe pinned to 0.17.7 now, and the move to 1.0 treated as a planned follow-up.
   - Keep every `sentry_*` call inside one private adapter (ADR 0003 style) so the churn stays local.
2. **Logs are on by default and cannot be switched off with an option since 0.17.0;** `before_send_log` is the filter (CHANGELOG 0.17.0).
   - With `require_user_consent`, nothing is uploaded until consent.
   - Decide whether aIDE's minimum-level filter lives in the sink (cheaper, nothing is enqueued) or in `before_send_log`.
3. **Who owns the DSN?**
   - The consumer application, through `ApplicationConfig`. aIDE as a library must not ship a DSN.
   - Should aIDE also honour the `SENTRY_DSN` environment variable the SDK reads by default (https://docs.sentry.io/platforms/native/configuration/options/)? That could unexpectedly turn on reporting in a consumer app that never opted in. Consider always setting the DSN explicitly, empty when unconfigured.
4. **Init timing.**
   - The Qt guide inits before `QApplication`. aIDE can only init inside `Application`'s constructor, so very early Qt or static-init crashes are missed.
   - Option: a public `aide::initErrorReporting(const ApplicationConfig&)` the consumer may call in `main()` before constructing `Application`.
5. **Shutdown ordering.**
   - Loggers outlive `Application` (static map, `loggerfactory.cpp:19-23`). After `sentry_close`, `sentry_log` returns `DISABLED`, so that is safe, but records logged during static destruction are not sent.
   - `shutdown_timeout` (2000 ms by default) can delay exit.
6. **Sanitizers.** `dev` uses ASAN+UBSAN (`CMakePresets.json:116-119`). Only `native` is documented as ASAN/TSAN-compatible, and crashpad/breakpad/inproc install signal and exception handlers.
   - Use `backend=none` in the dev/CI presets and in unit tests, and never call `sentry_init` with a crash backend from `ut.aide`.
7. **Static versus shared.** The ConanCenter default is a static sentry (`shared=False`), and the `sentry::sentry` target adds `SENTRY_BUILD_STATIC`.
   - In `*-shared` presets a static, PIC sentry linked into `AideLogger`/`AideCore` is fine if it stays a PRIVATE dependency. If a consumer also links sentry itself, there would be two SDK instances, so document "aIDE owns sentry; consumers call through aIDE", or offer `shared=True`.
   - Licences: sentry-native is MIT, so there is no LGPL issue like ADS.
8. **Transitive dependencies.** curl and openssl on Linux and macOS (and with crashpad, zlib and libunwind) enlarge the Conan graph and the licence list.
   - Alternative: `transport=custom` with a Qt Network transport, which reuses Qt and drops curl/openssl; that is extra work (≈2 days).
9. **Privacy.**
   - Log messages contain paths (user names) and possibly document names.
   - The SDK sends device and OS info by default and an installation ID as `user.id`.
   - Needs a scrubber in `before_send_log`/`before_send`, documentation for consumers, and GDPR wording in the consent UI.
10. **Volume and cost.** Debug builds log at trace level (`aide/src/logger/CMakeLists.txt:36-41`). The sink should apply its own minimum level, and Sentry Logs quota and pricing are a product decision outside this research.
11. **`std::format_string::get()`.** Capturing the template in the `LogEvent` variant relies on access to the format string's text, which was standardised after C++20's initial publication (P2508). Check availability on the supported compilers (clang/libstdc++, MSVC) before choosing variant (b); variant (a) avoids it.
12. **The `native` backend's maturity.** It was introduced as experimental in 0.13.2 and is actively changing (fixes in every 0.17.x and 1.0 beta). Prefer crashpad for production unless the sandbox or sanitizer constraints apply.

## 6. Sources

- aIDE repository at commit `c297533a` (branch `tool-windows/07-title-bar-drag`), with the file:line references above.
- sentry-native README, CHANGELOG, `include/sentry.h`, CMakeLists.txt @ `b23136e0b70d`: https://github.com/getsentry/sentry-native (also `include/sentry.h` @ tag `0.16.8`, and the GitHub releases for `1.0.0-beta.1`/`beta.2` and `0.17.7`).
- Sentry docs, fetched 2026-12-07:
  - Native Logs: https://docs.sentry.io/platforms/native/logs/
  - Backend trade-offs: https://docs.sentry.io/platforms/native/advanced-usage/backend-tradeoffs/
  - Qt guide: https://docs.sentry.io/platforms/native/guides/qt/
  - Options: https://docs.sentry.io/platforms/native/configuration/options/
  - Data collected: https://docs.sentry.io/platforms/native/data-management/data-collected/
- conan-center-index `recipes/sentry-native` (`config.yml`, `all/conanfile.py`, `all/conandata.yml`) @ `089051d57770`: https://github.com/conan-io/conan-center-index/tree/master/recipes/sentry-native
- spdlog v1.17.0: `include/spdlog/sinks/base_sink.h`, `include/spdlog/details/log_msg.h`, `include/spdlog/mdc.h`, README "Mapped Diagnostic Context": https://github.com/gabime/spdlog
