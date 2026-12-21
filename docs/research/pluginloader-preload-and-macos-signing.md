# Pre-loading plugin DLLs on Windows, and plugin signing on macOS

Research for [#306](https://github.com/mrpilot2/aide/issues/306), a follow-up to the loading research for [#292](https://github.com/mrpilot2/aide/issues/292) (`docs/research/`, "Loading and unloading Qt plugin libraries").
It reports facts and trade-offs only; the decisions belong to the tickets.

Sources were read in December 2026: Qt source at tags v6.10.2 and v6.5.0, Microsoft Learn, Apple developer documentation, and Apple's open-source dyld (commit `fd8d0c4`).
**[source]** / **[docs]**: stated by the cited source. **[inference]**: follows from the cited sources but is not stated by them.
**[unverified]**: could not be confirmed from a primary source. Nothing was run on Windows or macOS.

## The question

1. On Windows, aIDE pre-loads each plugin DLL with `LoadLibraryEx` so that only this load searches the plugin's folder for dependent DLLs. Does a later `QPluginLoader::load()` of the same path reuse that module (reference count) rather than load it again or fail? Is the metadata still read as expected? What are the pitfalls (paths, flags, `FreeLibrary`)?
2. On macOS, how does a hardened application with library validation treat a plugin signed by a different Team ID, or unsigned? What does `dlopen` report, and how does `QPluginLoader::errorString()` show it? Which entitlement changes this, and what does that mean for notarization, quarantine and Apple silicon?

## TL;DR

**Windows.**
- Qt calls plain `LoadLibrary` (no flags) on the native-separator form of the canonical path. For a module already in the process, `LoadLibrary` increments the per-process reference count and returns the same module. Its dependent DLLs are then already loaded too. So Qt's load succeeds and reuses aIDE's module **[docs + source; inference that path matching holds, needs a run]**.
- Metadata is unaffected: Qt reads it from the file on disk whenever *its own* handle is null, and aIDE's handle is invisible to Qt **[source]**.
- But pre-loading runs `DllMain` and the plugin's static constructors. aIDE must therefore call `metaData()` and check it *before* the pre-load, or it loses the "refuse before plugin code runs" property from #292 **[docs + inference]**.
- Use `LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS` with an absolute, backslash path. This works on every Windows version Qt 6 supports. `LOAD_WITH_ALTERED_SEARCH_PATH` cannot be combined with these flags.
- Pass exactly the string Qt will use, `QDir::toNativeSeparators(QFileInfo(p).canonicalFilePath())`, so symlinks and separators cannot make the two loads differ.
- Qt pins the module (`PreventUnloadHint`). aIDE's own handle should still be balanced with one `FreeLibrary`, after `QPluginLoader::load()` succeeded or after it failed.

**macOS.**
- With the hardened runtime, library validation is on by default. dyld then only loads code signed by Apple or with the host's Team ID. A plugin signed by another Team ID, ad-hoc signed or unsigned is refused **[docs]**.
- dyld reports `code signature in <UUID> '<path>' not valid for use in process: <kernel message>` **[source]**. The kernel's text, commonly `mapping process and mapped file (non-platform) have different Team IDs`, is not in open source **[unverified]**.
- Qt shows it as `Cannot load library <path>: dlopen(<path>, 0x0085): …`. `errorString()` therefore carries the reason **[source + inference]**.
- The fix is the host entitlement `com.apple.security.cs.disable-library-validation` **[docs]**. `allow-unsigned-executable-memory` has nothing to do with it.
- Notarization still works with that entitlement, but Gatekeeper runs extra checks on such apps **[docs]**.
- Quarantined (downloaded) plugins load only if notarized, or after the user approves them in System Settings **[docs]**.
- On Apple silicon every arm64 binary must be at least ad-hoc signed, whatever the entitlements **[docs]**.

## 1. Windows: pre-load with `LoadLibraryEx`, then `QPluginLoader::load()`

### What Qt does

- `QPluginLoader::setFileName()` → `locatePlugin()` turns an absolute path to an existing file into `QFileInfo::canonicalFilePath()` ([qpluginloader.cpp L223, L294](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qpluginloader.cpp#L223)). On Windows this resolves symbolic links component by component, using `/` separators ([`slowCanonicalized`](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/io/qfilesystemengine.cpp#L38), [`canonicalName`](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/io/qfilesystemengine_win.cpp#L938)). It does not expand 8.3 short names: no `GetLongPathName` in this path **[source]**.
- `QLibraryStore::findOrCreate` keys Qt's own library registry by that file name ([qlibrary.cpp L393](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qlibrary.cpp#L393)). Qt has no knowledge of handles obtained outside `QLibrary`/`QPluginLoader` **[source]**.
- `QLibraryPrivate::updatePluginState()` checks `pHnd`, Qt's own handle. If it is null, Qt reads the metadata from the file with `findPatternUnloaded()`: `QFile::open(ReadOnly)`, `map()`, then the PE parser. Only if Qt itself already loaded the library does it query the loaded image ([L722](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qlibrary.cpp#L722), [L214](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qlibrary.cpp#L214)). An aIDE pre-load therefore changes nothing about how the metadata is read **[source]**.
- `QFile` on Windows opens with `FILE_SHARE_READ | FILE_SHARE_WRITE` ([qfsfileengine_win.cpp L74](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/io/qfsfileengine_win.cpp#L74)). Opening a DLL for reading while it is mapped as an image is expected to work **[inference, needs a run]**. The question goes away if aIDE reads the metadata before pre-loading, which it has to do anyway (see below).
- `QLibraryPrivate::load_sys()` for a plugin with an absolute path makes exactly one attempt: `LoadLibrary(QDir::toNativeSeparators(fileName))`. That is plain `LoadLibraryW`, with no `LoadLibraryEx` flags. A plugin never gets a `.dll` variant ([qlibrary_win.cpp L26–L58](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qlibrary_win.cpp#L26)). The same code is in [v6.5.0](https://github.com/qt/qtbase/blob/v6.5.0/src/corelib/plugin/qlibrary_win.cpp#L63) **[source]**.
- On failure: `Cannot load library <native path>: <FormatMessage text>`. On success, `GetModuleFileName` gives `qualifiedFileName`. With `PreventUnloadHint`, the default for `QPluginLoader`, Qt pins the module with `GetModuleHandleEx(GET_MODULE_HANDLE_EX_FLAG_PIN | …FROM_ADDRESS)` ([L89](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qlibrary_win.cpp#L89)) **[source]**.
- `unload()` calls `FreeLibrary` once for Qt's own reference ([qlibrary_win.cpp L101](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qlibrary_win.cpp#L101), [qlibrary.cpp L554](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qlibrary.cpp#L554)) **[source]**.

### What Windows does

- "The system maintains a per-process reference count on all loaded modules. Calling **LoadLibrary** increments the reference count." ([LoadLibraryW](https://learn.microsoft.com/en-us/windows/win32/api/libloaderapi/nf-libloaderapi-loadlibraryw)) **[docs]**
- "The reference count is also incremented by a call to LoadLibraryEx unless the module is being loaded for the first time and is being loaded as a data or image file." ([FreeLibrary](https://learn.microsoft.com/en-us/windows/win32/api/libloaderapi/nf-libloaderapi-freelibrary)) **[docs]**
- `LOAD_LIBRARY_AS_DATAFILE`, `…_EXCLUSIVE` and `…AS_IMAGE_RESOURCE` behave differently. If the module was not already loaded as a DLL, they create a separate data or image mapping, do not increment the reference count, and keep the module invisible to `GetModuleHandle`. Two such calls create "two separate mappings" ([LoadLibraryExW, Remarks](https://learn.microsoft.com/en-us/windows/win32/api/libloaderapi/nf-libloaderapi-loadlibraryexw)) **[docs]**. aIDE must therefore pre-load as a real DLL, with no data-file flags, or Qt's `LoadLibrary` would do a fresh executable load with the standard search order.
- Microsoft Learn has no sentence of the form "if the module is already loaded, the function returns its handle and increments the reference count" on the current `LoadLibrary`/`LoadLibraryEx` pages (checked December 2026). The documented facts are the reference-count statements above and these:
  - "If the string specifies a fully qualified path, the function searches only that path for the module." ([LoadLibraryExW](https://learn.microsoft.com/en-us/windows/win32/api/libloaderapi/nf-libloaderapi-loadlibraryexw))
  - The **loaded-module list**: "The system can check to see whether a DLL with the same module name is already loaded into memory (no matter which folder it was loaded from)." ([Search order](https://learn.microsoft.com/en-us/windows/win32/dlls/dynamic-link-library-search-order))
  - `GetModuleHandleEx` compares names "case independently" ([GetModuleHandleExW](https://learn.microsoft.com/en-us/windows/win32/api/libloaderapi/nf-libloaderapi-getmodulehandleexw)).

  How the loader decides that a *full-path* load is "the same module" is **not documented**: by path string, by normalised path, or by file identity. Equal paths reusing the module is the observed, well-known behaviour. Different spellings of the same file are the open question **[unverified, needs a run]**.
- Dependencies: "If a DLL has dependencies, then the system searches for the dependent DLLs as if they were loaded by using only their module names" ([Search order](https://learn.microsoft.com/en-us/windows/win32/dlls/dynamic-link-library-search-order)). After the pre-load, every dependency is in the loaded-module list. Qt's second load of the same module needs no new search **[inference]**.
- Separators: "When specifying a path, be sure to use backslashes (\\), not forward slashes (/)" ([LoadLibraryExW](https://learn.microsoft.com/en-us/windows/win32/api/libloaderapi/nf-libloaderapi-loadlibraryexw), [LoadLibraryW](https://learn.microsoft.com/en-us/windows/win32/api/libloaderapi/nf-libloaderapi-loadlibraryw)) **[docs]**.

### Flags for the pre-load

| Flag | Facts ([LoadLibraryExW](https://learn.microsoft.com/en-us/windows/win32/api/libloaderapi/nf-libloaderapi-loadlibraryexw)) |
| --- | --- |
| `LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR` (0x100) | Puts the DLL's folder first in the search for its dependencies. "Directories in the standard search path are not searched." "The *lpFileName* parameter must specify a fully qualified path." Cannot be combined with `LOAD_WITH_ALTERED_SEARCH_PATH`. Combine it with `LOAD_LIBRARY_SEARCH_DEFAULT_DIRS` to also search the application folder, `System32` and `AddDllDirectory` folders |
| `LOAD_LIBRARY_SEARCH_DEFAULT_DIRS` (0x1000) | Application folder + `System32` + user folders. No `PATH`, no current folder |
| `LOAD_WITH_ALTERED_SEARCH_PATH` (0x8) | With an absolute path, the standard order, but starting in the DLL's folder instead of the executable's. That includes `PATH`. With a relative path, "the behavior is undefined". "Cannot be combined with any LOAD_LIBRARY_SEARCH flag" |

- The `LOAD_LIBRARY_SEARCH_*` flags need KB2533623 only on Windows 7, Server 2008 R2, Vista and Server 2008 ([LoadLibraryExW](https://learn.microsoft.com/en-us/windows/win32/api/libloaderapi/nf-libloaderapi-loadlibraryexw)). Qt 6 supports only Windows 10 (1809+) and 11 ([Supported Platforms](https://doc.qt.io/qt-6/supported-platforms.html)), so the flags are always available **[docs]**.
- Recommended: `LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS`. `DLL_LOAD_DIR` alone would not find a dependency that is installed only in `System32` and not yet loaded, for example the MSVC runtime from the redistributable **[docs + inference]**.

### Order and reference counting for aIDE

1. `QPluginLoader loader(path); loader.metaData()`, then check IID and aIDE's version and build facts. No plugin code has run yet **[source]**.
2. `HMODULE h = LoadLibraryExW(nativeCanonical, nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS)`. This runs `DllMain` and the plugin's static constructors: "the system calls the DLL's DllMain function with the DLL_PROCESS_ATTACH value" ([LoadLibraryW](https://learn.microsoft.com/en-us/windows/win32/api/libloaderapi/nf-libloaderapi-loadlibraryw)). Pre-loading before the metadata check would undo the #292 guarantee **[docs + inference]**. Failure here is the real "dependency missing" error. Report it with `GetLastError()`, for example `ERROR_MOD_NOT_FOUND` 126.
3. `loader.load()`. Qt's `LoadLibrary` increments the count to 2 and pins the module **[docs + source]**.
4. `FreeLibrary(h)`, whether step 3 succeeded or failed. After a success the module is pinned, so it stays: "The module stays loaded until the process is terminated, no matter how many times FreeLibrary is called" ([GetModuleHandleExW](https://learn.microsoft.com/en-us/windows/win32/api/libloaderapi/nf-libloaderapi-getmodulehandleexw)). After a failure it is unloaded properly. Without this call aIDE leaks one reference. That does no harm while the module is pinned, but it would keep a module that fails to load mapped until exit **[docs + inference]**.

- `nativeCanonical` = `QDir::toNativeSeparators(QFileInfo(path).canonicalFilePath())`. It is the string Qt will compute itself. `canonicalFilePath()` is idempotent, so Qt passes the same characters to `LoadLibrary`, and the loader's matching rules no longer matter **[source + inference]**. Avoid 8.3 short names in plugin paths: Qt does not expand them, and how the loader treats a long and a short spelling is not documented.
- Do not rely on Qt's `qualifiedFileName`. It is built from `GetModuleFileName`, which reports the name the module was *first* loaded under, aIDE's spelling ([L76](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qlibrary_win.cpp#L76)) **[source + inference]**.

## 2. macOS: hardened runtime, library validation and plugins

### What Apple documents

- "The Hardened Runtime enables library validation by default. This security-hardening feature prevents a program from loading frameworks, plug-ins, or libraries unless they're either signed by Apple or signed with the same Team ID as the main executable. The macOS dynamic linker (`dyld`) provides a detailed error message when the system prevents code from loading due to library validation. Use the [`com.apple.security.cs.disable-library-validation`] entitlement if your program loads plug-ins that are signed by other third-party developers." ([disable-library-validation](https://developer.apple.com/documentation/bundleresources/entitlements/com.apple.security.cs.disable-library-validation)) **[docs]**
- "Because library validation is such an important security-hardening feature, Gatekeeper runs extra security checks on programs that have it disabled." (same page) **[docs]**
- "You add entitlements only to executables. Shared libraries, frameworks, and in-process plug-ins inherit the entitlements of their host executable." ([Hardened Runtime](https://developer.apple.com/documentation/security/hardened-runtime)) Notarization requires the hardened runtime (same page; [Notarizing](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution)) **[docs]**.
- "Plug-ins don't declare their own entitlements. Instead, they inherit the entitlements of the host process. Therefore, a host app must include all the entitlements that prospective plug-ins require, even when the plug-ins are notarized separately." ([Notarizing](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution)) **[docs]**
- A host that hosts plug-ins may also carry `com.apple.security.get-task-allow` to debug them, "if it also includes the [disable-library-validation entitlement]". "Don't disable library validation for executables that don't host plug-ins" ([Resolving common notarization issues](https://developer.apple.com/documentation/security/resolving-common-notarization-issues)). Notarization does not forbid `disable-library-validation` **[docs]**.
- `com.apple.security.cs.allow-unsigned-executable-memory` is about writable and executable memory without `MAP_JIT` ([docs](https://developer.apple.com/documentation/bundleresources/entitlements/com.apple.security.cs.allow-unsigned-executable-memory)). It has no effect on library validation **[docs]**.
- Quarantine: "In macOS 10.15 and later, apps can load quarantined plug-ins — those downloaded from the internet or transferred with AirDrop — only if the plug-in is notarized. For plug-ins that aren't notarized, the user must explicitly approve the plug-in by opening the System Preferences app and navigating to the General tab in Security & Privacy." ([Notarizing](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution)) **[docs]**. This applies independently of library validation **[inference]**. A user can remove the quarantine with `xattr -d com.apple.quarantine`.
- Apple silicon: "the operating system enforces that any executable must be signed before it's allowed to run. … a simple ad-hoc signature is sufficient." The linker ad-hoc signs automatically. Tools that modify a binary after linking (`strip`, `install_name_tool`) require a new `codesign`. Ad-hoc signatures "cannot pass through Gatekeeper" ([Big Sur universal apps release notes](https://developer.apple.com/documentation/macos-release-notes/macos-big-sur-11_0_1-universal-apps-release-notes)) **[docs]**. A fully unsigned arm64 dylib cannot run even with library validation disabled **[inference, needs a run]**.

### What dyld and Qt report

- dyld asks the kernel through `fcntl(F_CHECK_LV)` for every image, signed or not. On refusal it reports `code signature in <UUID> '<path>' not valid for use in process: <message from kernel>` ([Loader.cpp L1641](https://github.com/apple-oss-distributions/dyld/blob/fd8d0c4d52320ebf64db34f3cb280310d905c5ae/dyld/Loader.cpp#L1641)). A signature the kernel rejects when registering yields `code signature invalid in <UUID> '<path>' (errno=…)` ([DyldDelegates.cpp L657](https://github.com/apple-oss-distributions/dyld/blob/fd8d0c4d52320ebf64db34f3cb280310d905c5ae/dyld/DyldDelegates.cpp#L657)). `dlopen` wraps it as `dlopen(<path>, 0x%04X): <diag>` ([DyldAPIs.cpp L1426](https://github.com/apple-oss-distributions/dyld/blob/fd8d0c4d52320ebf64db34f3cb280310d905c5ae/dyld/DyldAPIs.cpp#L1426)), and path searches add `tried: '<path>' (<reason>)` **[source]**.
- The kernel's message text comes from closed-source AMFI. The strings `mapping process and mapped file (non-platform) have different Team IDs` (different or missing Team ID) and `library load disallowed by system policy` (policy, for example quarantine) are widely reported but **[unverified]** from a primary source.
- Qt: `dlopen` with `RTLD_LAZY | RTLD_LOCAL | RTLD_NODELETE` by default ([qlibrary_unix.cpp L115](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qlibrary_unix.cpp#L115)). That is mode `0x0085` with macOS `<dlfcn.h>` values **[inference]**. For an absolute path that exists, Qt stops after the first failure ([L218](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qlibrary_unix.cpp#L218)), tries the CFBundle fallback, and then sets `errorString = tr("Cannot load library %1: %2").arg(fileName, dlerror())` ([L245](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qlibrary_unix.cpp#L245); same text in [v6.5.0 L253](https://github.com/qt/qtbase/blob/v6.5.0/src/corelib/plugin/qlibrary_unix.cpp#L253) via `qdlerror()`) **[source]**.
- Expected `QPluginLoader::errorString()`: `Cannot load library /…/p.dylib: dlopen(/…/p.dylib, 0x0085): tried: '/…/p.dylib' (code signature in <UUID> '/…/p.dylib' not valid for use in process: …)`, possibly with more `tried:` entries **[inference, needs a run]**. aIDE can show it as is. Recognising it should rely on the stable dyld part, `not valid for use in process`, not on the kernel text.
- Metadata reading (`metaData()`) parses the file and does not `dlopen`, except for encrypted Mach-O (#292 research). It therefore succeeds for a plugin that library validation will later refuse. Refusal shows up only at `load()` **[source + inference]**.
- Under the hardened runtime dyld ignores `DYLD_*` path variables, and implicit `@rpath` expansions to relative paths are refused (`relative path not allowed in hardened program`, [Loader.cpp L889](https://github.com/apple-oss-distributions/dyld/blob/fd8d0c4d52320ebf64db34f3cb280310d905c5ae/dyld/Loader.cpp#L889)) **[source]**. Plugin dependencies need absolute or `@loader_path`/`@rpath` install names that resolve to absolute paths **[inference]**.

### Consequences for aIDE

| Host signing | Plugin | Expected result |
| --- | --- | --- |
| Hardened, no DLV entitlement | Same Team ID | Loads **[docs]** |
| Hardened, no DLV entitlement | Other Team ID / ad-hoc / no Team ID | Refused, dyld message above **[docs; message text needs a run]** |
| Hardened + `disable-library-validation` | Other Team ID or ad-hoc | Loads **[docs]** |
| Any | Unsigned arm64 | Refused by the kernel on Apple silicon **[docs + inference, needs a run]** |
| Any | Quarantined, not notarized | Refused until approved or quarantine removed **[docs; exact flow needs a run]** |
| Not hardened (cannot be notarized) | Any signed | No library validation **[docs]** |

aIDE itself cannot set the entitlement: it is the client application's signing decision. aIDE should document it, and the client's `.entitlements` should be picked up by `macdeployqt` ([Qt for macOS – Deployment](https://doc.qt.io/qt-6/macos-deployment.html): "macdeployqt will automatically use the first .entitlements file it finds in the Contents/Resources/ subdirectory").

## Confirmed from docs/source vs. needs a real run

**Confirmed (docs/source):**
- Qt's Windows load is plain `LoadLibrary(toNativeSeparators(canonicalPath))`, one attempt for plugins, then a pin. Unload is one `FreeLibrary`.
- Qt reads plugin metadata from disk whenever its own handle is null. External handles are invisible to Qt.
- `LoadLibrary`/`LoadLibraryEx` (non-data-file) increment the reference count. Data-file flags create separate mappings. Pins survive `FreeLibrary`.
- `LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR` needs an absolute path and cannot be combined with `LOAD_WITH_ALTERED_SEARCH_PATH`. KB2533623 is irrelevant on Qt 6 platforms.
- Pre-loading runs `DllMain` and static initialisation.
- Hardened runtime ⇒ library validation (Apple or same Team ID). `disable-library-validation` lifts it and is compatible with notarization, with extra Gatekeeper checks. Plug-ins inherit host entitlements.
- Quarantined plug-ins need notarization or user approval. arm64 code must be at least ad-hoc signed.
- dyld's message format, and Qt's `Cannot load library %1: %2` with `dlerror()`.

**Needs a real run:**
- Windows: the same full path gives the same `HMODULE` and no second mapping (expected). What happens with different spellings (`/` vs `\`, case, 8.3 short name, directory symlink or junction vs target)? Can `QFile` open and map a DLL that is already loaded?
- macOS: the exact kernel text for each case and the full `errorString()`. Unsigned arm64 behaviour with and without DLV. The quarantine prompt and approval flow on current macOS. Whether an ad-hoc-signed *host* with the hardened runtime enforces library validation at all.

## Verification procedures

### Windows (MSVC, Qt ≥ 6.5, one console test program)

Layout: `app\probe.exe`, plus `app\plugins\p\p.dll`, a `Q_PLUGIN_METADATA` plugin linked against `app\plugins\p\dep.dll`, which is not on `PATH`.

1. **Baseline**: `QPluginLoader("…\p.dll").load()` without a pre-load. Expect `false`, with `errorString()` ending in "The specified module could not be found." This confirms that the pre-load is needed.
2. `metaData()` before the pre-load. Expect the JSON, and no `DllMain` (log from `DllMain`/a static constructor in `p.dll`).
3. `h = LoadLibraryExW(nativeCanonical, nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS)`. Expect non-null, with `DllMain` logged once.
4. Count modules with `EnumProcessModules` (or `CreateToolhelp32Snapshot`), then `loader.load()`. Expect `true`, an unchanged module count, and no second `DllMain`.
5. `GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)<address of a function in p.dll, e.g. a vtable entry of loader.instance()>, &m)`. Expect `m == h`.
6. Call `metaData()` again after the pre-load, on a fresh `QPluginLoader`. Expect the same JSON. This covers the `QFile`-on-a-mapped-DLL question.
7. `FreeLibrary(h)`, then call into the plugin. It still works because it is pinned. `loader.unload()` leaves the module in `EnumProcessModules`.
8. Repeat steps 3–5, giving `LoadLibraryExW` a *different* spelling from the one Qt uses: forward slashes, a different case, the `GetShortPathNameW` form, and a path through `mklink /D` / `mklink /J`. For each, record whether `m == h` and whether the module count grows. A second copy of the module means a second `DllMain` and duplicated globals.
9. Optional: loader snaps (`gflags /i probe.exe +sls` under WinDbg) to see which folders are searched in steps 1 and 3.

### macOS (Apple silicon and Intel if available, current macOS)

Build `Probe.app`, which calls `QPluginLoader::load()` and prints `errorString()`, and the plugin `p.dylib`. Sign the host with a Developer ID identity, `codesign -f -o runtime --timestamp -s "Developer ID Application: …" Probe.app`, in two variants: without entitlements, and with an `.entitlements` file containing `com.apple.security.cs.disable-library-validation = true`. Check with `codesign -d --entitlements - Probe.app` and `codesign -dv --verbose=4` (`TeamIdentifier`, `flags=0x10000(runtime)`).

Plugin variants, each verified with `codesign -dv`:
1. Same Team ID.
2. Different Team ID (a second developer account), or a self-signed certificate as a stand-in, noted as such.
3. Ad-hoc: `codesign -f -s - p.dylib`.
4. Unsigned: `codesign --remove-signature p.dylib`.
5. Ad-hoc plus quarantine: `xattr -w com.apple.quarantine "0081;$(printf %x $(date +%s));Safari;" p.dylib`.
6. Notarized plus quarantine, if feasible.

For each host × plugin pair, record `load()`, `errorString()`, and the system log: `log stream --style compact --predicate 'process == "kernel" OR process == "amfid" OR process == "syspolicyd"'`. Also record whether macOS shows a prompt or a Security & Privacy entry (variant 5), and `spctl -a -vv -t exec Probe.app` for the DLV host.
Expected: variants 2–4 fail without DLV; 2–3 load with DLV; 4 fails on arm64 in both cases; 5 is refused or prompts until approved.

## Sources

- Qt source v6.10.2: [qlibrary_win.cpp](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qlibrary_win.cpp) (`load_sys`, `unload_sys`), [qlibrary_unix.cpp](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qlibrary_unix.cpp) (`load_sys`), [qlibrary.cpp](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qlibrary.cpp) (`findPatternUnloaded`, `QLibraryStore::findOrCreate`, `load`, `unload`, `updatePluginState`), [qpluginloader.cpp](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qpluginloader.cpp) (`locatePlugin`, `setFileName`), [qfilesystemengine.cpp](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/io/qfilesystemengine.cpp), [qfilesystemengine_win.cpp](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/io/qfilesystemengine_win.cpp), [qfsfileengine_win.cpp](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/io/qfsfileengine_win.cpp); v6.5.0: [qlibrary_win.cpp](https://github.com/qt/qtbase/blob/v6.5.0/src/corelib/plugin/qlibrary_win.cpp), [qlibrary_unix.cpp](https://github.com/qt/qtbase/blob/v6.5.0/src/corelib/plugin/qlibrary_unix.cpp)
- Qt docs: [Supported Platforms](https://doc.qt.io/qt-6/supported-platforms.html), [Qt for macOS – Deployment](https://doc.qt.io/qt-6/macos-deployment.html)
- Microsoft Learn: [LoadLibraryExW](https://learn.microsoft.com/en-us/windows/win32/api/libloaderapi/nf-libloaderapi-loadlibraryexw), [LoadLibraryW](https://learn.microsoft.com/en-us/windows/win32/api/libloaderapi/nf-libloaderapi-loadlibraryw), [FreeLibrary](https://learn.microsoft.com/en-us/windows/win32/api/libloaderapi/nf-libloaderapi-freelibrary), [GetModuleHandleExW](https://learn.microsoft.com/en-us/windows/win32/api/libloaderapi/nf-libloaderapi-getmodulehandleexw), [Dynamic-link library search order](https://learn.microsoft.com/en-us/windows/win32/dlls/dynamic-link-library-search-order)
- Apple: [disable-library-validation](https://developer.apple.com/documentation/bundleresources/entitlements/com.apple.security.cs.disable-library-validation), [allow-unsigned-executable-memory](https://developer.apple.com/documentation/bundleresources/entitlements/com.apple.security.cs.allow-unsigned-executable-memory), [Hardened Runtime](https://developer.apple.com/documentation/security/hardened-runtime), [Notarizing macOS software before distribution](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution), [Resolving common notarization issues](https://developer.apple.com/documentation/security/resolving-common-notarization-issues), [macOS Big Sur universal apps release notes](https://developer.apple.com/documentation/macos-release-notes/macos-big-sur-11_0_1-universal-apps-release-notes)
- dyld source (apple-oss-distributions, commit fd8d0c4): [Loader.cpp](https://github.com/apple-oss-distributions/dyld/blob/fd8d0c4d52320ebf64db34f3cb280310d905c5ae/dyld/Loader.cpp), [DyldDelegates.cpp](https://github.com/apple-oss-distributions/dyld/blob/fd8d0c4d52320ebf64db34f3cb280310d905c5ae/dyld/DyldDelegates.cpp), [DyldAPIs.cpp](https://github.com/apple-oss-distributions/dyld/blob/fd8d0c4d52320ebf64db34f3cb280310d905c5ae/dyld/DyldAPIs.cpp)
