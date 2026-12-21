# Loading and unloading Qt plugin libraries

Research for [#292](https://github.com/mrpilot2/aide/issues/292), part of the plugin system map [#290](https://github.com/mrpilot2/aide/issues/290).
It reports facts and trade-offs only; the decisions belong to the tickets #292 blocks.

Sources were read in December 2026: Qt documentation 6.12, Qt source at tags v6.10.2 and v6.5.0, and the platform vendors' own documentation and source.
Statements marked **[tested]** were also reproduced in a throwaway project; see [Local experiment](#local-experiment).
Statements marked **[inference]** follow from the cited sources but are not stated by them.
Statements marked **[unverified]** could not be confirmed. Nothing was run on Windows or macOS.

## What matters for aIDE

- **Metadata can be read safely before loading.** `QPluginLoader::metaData()` parses the file without running plugin code, except for encrypted Mach-O files. It is the only place where a mismatch can be refused before the plugin's static constructors run.
- **Qt's own checks are weaker than the map's "exact version" rule.** Qt accepts a plugin built with an older minor version, never compares patch versions, and compares debug/release only on Windows. It knows nothing about the compiler, the standard library or aIDE. aIDE has to put those facts in the metadata itself.
- **Unloading is unreliable by design.** Qt keeps plugins in memory by default. macOS often refuses to unload, and so does glibc for GCC-built plugins. Where unloading does happen, a registered meta type alone is enough to crash the application. "The library may stay in memory until exit", as the map already says, matches Qt's default.
- **A static aIDE in both the application and a plugin gives two aIDEs.** Global state is duplicated and `qobject_cast` to aIDE classes fails, silently.
- **A static aIDE exported from the executable** can work, but differently on each platform, and it ties each plugin to one executable on Windows and macOS. **A shared aIDE** behaves the same way everywhere, and CI already builds it on all three platforms.
- **On Windows, Qt does not search the plugin's own folder for the plugin's dependent DLLs.**
- **On macOS, a hardened application refuses third-party plugins** unless the client disables library validation.
- **LGPL**: a plugin that links Qt or ADS dynamically can keep its own licence, but whoever distributes it has notice duties of their own.

## 1. `QPluginLoader`

### Reading metadata without running plugin code

- `metaData()` returns the JSON given to `Q_PLUGIN_METADATA` "without actually loading the plugin" ([QPluginLoader](https://doc.qt.io/qt-6/qpluginloader.html#metaData)). Qt opens the file, maps it into memory and parses the ELF, Mach-O or PE structure ([qlibrary.cpp](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qlibrary.cpp#L214)). **[tested]** The library was not mapped as code and no static constructor ran.
- Exception: for an encrypted Mach-O library Qt loads the library first and then queries the metadata ([qlibrary.cpp](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qlibrary.cpp#L749)).
- The returned object has aIDE's JSON under `MetaData`, next to Qt's own `IID`, `className`, `version`, `debug` and `archlevel` ([qplugin_p.h](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qplugin_p.h)).
- The JSON file is read by `moc` at build time, must lie in an include directory, and there should be exactly one `Q_PLUGIN_METADATA` per plugin. The class must be default-constructible ([QtPlugin](https://doc.qt.io/qt-6/qtplugin.html#Q_PLUGIN_METADATA)). Values known only at build time, such as the compiler, therefore need a generated JSON file, for example from `configure_file` **[inference]**.
- Qt does not compare the `IID` when `QPluginLoader` loads a file ([`updatePluginState`](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qlibrary.cpp#L722)). The application must do it. Qt Creator rejects a plugin with a missing or different IID ([pluginspec.cpp](https://github.com/qt-creator/qt-creator/blob/master/src/libs/extensionsystem/pluginspec.cpp)).

### Qt's version and build checks

All of these run before the library is loaded ([`updatePluginState`](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qlibrary.cpp#L722)):

| Property | Qt's rule |
| --- | --- |
| Major version | Must be equal |
| Minor version | Plugin's must not be higher than the running Qt's; older is accepted |
| Patch version | Not checked. The metadata header stores only major and minor ([qplugin.h](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qplugin.h#L69)) |
| Debug/release | Must match on Windows with MSVC; not checked on Unix, nor on MinGW unless Qt was built debug-and-release ([qlibrary.cpp](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qlibrary.cpp#L44)) |
| CPU level (`archlevel`) | Reported in the metadata, but not checked by `QPluginLoader` |
| Compiler, standard library | Not checked |

The version rules are also documented in [Deploying Plugins](https://doc.qt.io/qt-6/deployment-plugins.html#loading-and-verifying-plugins-dynamically).

A second guard sits in the loader: code including Qt headers references a QtCore symbol for its Qt minor version, so loading it with an older QtCore fails even if nobody reads the metadata ([qversiontagging.h](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/global/qversiontagging.h)).

`QPluginLoader` cannot be used at all when Qt itself is linked statically ([QPluginLoader](https://doc.qt.io/qt-6/qpluginloader.html#details)). `AIDE_ALLOW_STATIC_QT=ON` therefore excludes loadable plugins.

### Load hints

| Hint | Effect |
| --- | --- |
| `PreventUnloadHint` | The default for `QPluginLoader` ([docs](https://doc.qt.io/qt-6/qpluginloader.html#loadHints-prop)). Uses `RTLD_NODELETE` on Unix ([source](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qlibrary_unix.cpp#L145)) and pins the module on Windows ([source](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qlibrary_win.cpp#L89)) |
| `ResolveAllSymbolsHint` | Uses `RTLD_NOW`, so a missing function is a load error instead of a failure at the first call ([source](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qlibrary_unix.cpp#L120), [dlopen(3)](https://man7.org/linux/man-pages/man3/dlopen.3.html)) |
| `ExportExternalSymbolsHint` | Uses `RTLD_GLOBAL`, so later libraries can resolve against this one. The default is `RTLD_LOCAL` |
| `DeepBindHint` | Linux only. The plugin prefers its own symbols over the application's, which would defeat sharing one aIDE **[inference]** |

- Setting hints replaces Qt's default, so `ResolveAllSymbolsHint` on its own also drops `PreventUnloadHint`.
- In current Qt, hints can only be added once a file name is set ([QLibrary](https://doc.qt.io/qt-6/qlibrary.html#loadHints-prop)). To clear the default, call `setLoadHints({})` *before* `setFileName()`. **[tested]** The reverse order silently has no effect in 6.10. Qt 6.5.0 replaced the hints instead ([source](https://github.com/qt/qtbase/blob/v6.5.0/src/corelib/plugin/qlibrary.cpp#L462)).

### Error reporting

- `errorString()` is the only channel: a translated, human-readable string, with no error code. It returns "Unknown error" when nothing is recorded ([source](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qpluginloader.cpp#L329)).
- A failed `dlopen` or `LoadLibrary` is passed on as the system's text ([Unix](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qlibrary_unix.cpp), [Windows](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qlibrary_win.cpp)). On Windows a missing *dependent* DLL is reported as "module not found", without naming it **[unverified]**.
- If the file does not exist, `fileName()` becomes empty ([docs](https://doc.qt.io/qt-6/qpluginloader.html#fileName-prop)), so the caller must keep the path for its own message.
- `QT_DEBUG_PLUGINS=1` prints diagnostics ([Deploying Plugins](https://doc.qt.io/qt-6/deployment-plugins.html#debugging-plugins)).

## 2. Unloading

### Whether the library leaves memory at all

`unload()` returning `true` does not mean the code is gone.

| Situation | Result |
| --- | --- |
| Default hints, any platform | Stays in memory; `unload()` still deletes the root object and returns `true` ([source](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qlibrary.cpp#L558)) **[tested on Linux]** |
| Another `QPluginLoader` still has it loaded | `unload()` returns `false` ([docs](https://doc.qt.io/qt-6/qpluginloader.html#unload)) |
| Linux, plugin built with GCC | GCC marks inline and template statics `STB_GNU_UNIQUE`, which "causes dlclose to be ignored" unless built with `-fno-gnu-unique` ([GCC](https://gcc.gnu.org/onlinedocs/gcc/Code-Gen-Options.html)). **[tested]** Qt's own meta type templates are enough to trigger it, so a small plugin that only registers a meta type stays loaded. The Clang-built one was unloaded |
| Linux, pending `thread_local` destructors | glibc keeps the library until they have run ([cxa_thread_atexit_impl.c](https://github.com/bminor/glibc/blob/master/stdlib/cxa_thread_atexit_impl.c), [dl-close.c](https://github.com/bminor/glibc/blob/master/elf/dl-close.c)) **[tested]** |
| macOS | Never unloaded if it has thread-local variables or Objective-C classes, or if the executable links it ([dlclose(3)](https://github.com/apple-oss-distributions/dyld/blob/main/doc/man/man3/dlclose.3)); dyld's source adds Swift, and exempts non-Swift `MH_BUNDLE` files from the Objective-C rule ([MachOAnalyzer.cpp](https://github.com/apple-oss-distributions/dyld/blob/main/common/MachOAnalyzer.cpp)). Qt's documentation says flatly that dynamic libraries cannot be unloaded on macOS ([QLibrary](https://doc.qt.io/qt-6/qlibrary.html#unload)) |
| Windows | Unloaded when the reference count reaches zero ([FreeLibrary](https://learn.microsoft.com/en-us/windows/win32/api/libloaderapi/nf-libloaderapi-freelibrary)) |

If a library stays loaded, its static variables are not initialised again when the plugin is enabled a second time ([QLibrary::LoadHint](https://doc.qt.io/qt-6/qlibrary.html#LoadHint-enum)). A plugin that supports disable and re-enable must reset its own state **[inference]**.

### What breaks if it really is unloaded

Anything that still points into the plugin's code or read-only data dangles. Qt's source states the assumption in a comment: "we assume that the meta object remains loaded forever (modern C++ libraries can't be unloaded from memory anyway)" ([qmetaobject.cpp](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/kernel/qmetaobject.cpp#L148)).

| Leftover | What Qt does | Consequence |
| --- | --- | --- |
| Live objects | Only the root object is deleted ([docs](https://doc.qt.io/qt-6/qpluginloader.html#unload)) | Any other plugin object, or host object holding a plugin callback, has its vtable or code in unmapped memory **[inference]** |
| Queued events | `~QObject` removes events posted *to* that object ([qobject.cpp](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/kernel/qobject.cpp#L204)) | A plugin-defined event posted to a *host* object, or a queued call to a plugin lambda, stays queued **[inference]** |
| Connections | Removed when sender or receiver is destroyed ([qobject.cpp](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/kernel/qobject.cpp)) | A lambda connected without a plugin-owned context object outlives the plugin; the slot object holds a pointer to plugin code ([qobjectdefs_impl.h](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/kernel/qobjectdefs_impl.h#L418)) |
| Statics | Destructors run at unload ([dlopen(3)](https://man7.org/linux/man-pages/man3/dlopen.3.html)) | Objects the plugin handed out from a static are destroyed under the host |
| Thread-locals | See above for Linux and macOS | On Windows, dynamic initialisation of a DLL's thread-locals does not run on threads that existed before the load ([MSVC thread](https://learn.microsoft.com/en-us/cpp/cpp/thread)). This affects loading as well as unloading |
| Plugin threads | Nothing | Must be stopped first. Waiting for them in `DllMain` can deadlock ([DLL best practices](https://learn.microsoft.com/en-us/windows/win32/dlls/dynamic-link-library-best-practices)) |
| Meta types | The registry keeps a raw pointer into the plugin ([qmetatype.cpp](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/kernel/qmetatype.cpp#L122)); `unregisterMetaType` is internal ([source](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/kernel/qmetatype.cpp#L922)) | **[tested]** `qRegisterMetaType`, unload, then `QMetaType::fromName` returns a "valid" type and using it crashes |
| Converters | Unregistered by a static guard ([qmetatype.h](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/kernel/qmetatype.h#L676)) | Safe |
| Translators | `~QTranslator` removes itself from the application ([qtranslator.cpp](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/kernel/qtranslator.cpp#L413)) | Safe if the plugin's translator is deleted before its `.qm` data goes; removal re-sends `LanguageChange` |
| Compiled-in resources | Can be removed explicitly with `Q_CLEANUP_RESOURCE()`, "for instance when unloading a plugin" ([Qt Resource System](https://doc.qt.io/qt-6/resources.html)) | Icons already created may still refer to the data **[unverified]** |
| `QStringLiteral` | The data sits in the library's read-only segment ([QString](https://doc.qt.io/qt-6/qstring.html#QStringLiteral)) | A string the host stored, such as a settings key or an action text, can dangle **[inference]** |
| `qAddPostRoutine` | Not removed. Qt warns that the module "may be unloaded long before" and points to `qRemovePostRoutine()` ([docs](https://doc.qt.io/qt-6/qcoreapplication.html#qAddPostRoutine)) | Crash at exit |

**Trade-off.** Disabling without unloading needs only the objects and registrations removed; stale code pointers stay valid. Real unloading also needs every row above to be handled, by third-party authors, and would still not happen on many macOS and GCC builds. What it would gain is memory and, on Windows, a file that can be replaced while the application runs (loaded DLLs are locked **[unverified]**).

## 3. Linkage

### Static aIDE in both the application and a plugin

Each binary gets its own copy of aIDE's code and variables. aIDE's current process-wide state would be duplicated:

- the logger map and log sink (`aide/src/core/loggerfactory.cpp`),
- the versionable and unversionable settings (`aide/src/include/aide/aidesettingsprovider.hpp`),
- the platform icon baseline (`aide/src/core/platformiconbaseline.cpp`), which ADR 0001 requires to be captured once per process,
- the "Got It" queue (`aide/src/gui/widgets/gotittooltip.cpp`),
- the spdlog registry, a function-local static ([registry-inl.h](https://github.com/gabime/spdlog/blob/v1.x/include/spdlog/details/registry-inl.h)).

**[tested on Linux, GCC and Clang]** The plugin saw its own zeroed counter instead of the application's, and `qobject_cast` to a library class returned null for the application's object. Nothing failed at build or load time.

Calls through a virtual interface pointer handed over by the application still reach the application's aIDE **[inference]**. The danger is in everything not reached through such a pointer: static functions, macros such as `AIDE_LOG_INFO`, and casts.

AddressSanitizer may report the duplicates: its one-definition-rule check is on at the strictest level by default ([flags](https://github.com/google/sanitizers/wiki/AddressSanitizerFlags)). That matters for the `dev` presets.

### Static aIDE exported from the executable

The plugin compiles against aIDE's headers, does not link aIDE, and takes the symbols from the running executable. CMake's switch is [`ENABLE_EXPORTS`](https://cmake.org/cmake/help/latest/prop_tgt/ENABLE_EXPORTS.html).

| | How it works | Limits |
| --- | --- | --- |
| Linux | The executable's symbols go into its dynamic symbol table (`-rdynamic`) and the loader resolves the plugin against them ([dlopen(3)](https://man7.org/linux/man-pages/man3/dlopen.3.html)) | Not tied to the executable's name. Hidden visibility breaks it **[tested]** |
| Windows | An import library is created for the executable and plugins link to it | The plugin imports from that executable by name, so another client, or a test runner, cannot load it **[inference]** |
| macOS | Plugins link to the executable with `-bundle_loader` | Tied to that executable as well **[inference]** |

Limits on every platform:

- The linker takes from a static library only the objects the application uses. **[tested]** A plugin calling an aIDE function the application never used failed to load with "undefined symbol", until the library was linked with CMake's [`WHOLE_ARCHIVE`](https://cmake.org/cmake/help/latest/manual/cmake-generator-expressions.7.html) feature.
- aIDE's own dependencies, spdlog and fmt, need the same treatment if public headers use them. `log_helper_macros.hpp` includes spdlog.
- Every *client* must set this up in its own executable, and give plugin authors its import library on Windows or its executable on macOS.
- A plugin that links static aIDE by mistake still loads. **[tested]** On Linux with exported symbols the executable's copy wins and all works; with hidden symbols the plugin silently uses its own copy.

### Shared aIDE

One copy per process on all platforms. **[tested on Linux]** State and all casts were consistent. It requires:

- `BUILD_SHARED_LIBS=ON` in the client, which then ships aIDE's libraries. aIDE splits into six (`aide/packaging/CMakeLists.txt`; `AideBuildInformation` is header-only).
- spdlog's registry to be reached through aIDE only. `log_helper_macros.hpp` already notes that on Windows and macOS each module has its own registry in shared builds, and routes through `LoggerMacros`.
- On Windows, the C++ runtime as a DLL (`/MD`) everywhere. With separate copies, memory allocated in one module and freed in another corrupts the heap ([Microsoft](https://learn.microsoft.com/en-us/cpp/c-runtime-library/potential-errors-passing-crt-objects-across-dll-boundaries)).
- Correct exports; see the next section.

CI already builds and tests shared aIDE on Linux, Windows and macOS (`.github/workflows/build_and_test.yml`), but without any plugin.

The same reasoning applies between plugins: a class or Service interface that one plugin defines and another uses has to come from one shared library, or be a pure interface identified by string (below) **[inference]**.

## 4. Symbol visibility and type identity

### Which cast relies on what

| Mechanism | Compares | Across libraries |
| --- | --- | --- |
| `qobject_cast` to a `Q_OBJECT` class | Address of `staticMetaObject` ([qmetaobject.cpp](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/kernel/qmetaobject.cpp#L385)) | Needs exactly one copy of the class |
| `qobject_cast` to a `Q_DECLARE_INTERFACE` interface | The IID string, via `qt_metacast` ([qobject.h](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/kernel/qobject.h#L454)) | Works with duplicate copies. It then does a `reinterpret_cast`, so both sides must agree on the layout; a version in the IID, as in Qt's `ViewerInterface/1.0` example ([How to Create Qt Plugins](https://doc.qt.io/qt-6/plugins-howto.html)), makes a change fail cleanly |
| `typeid`, `dynamic_cast`, `catch` with libstdc++ | Name address, then the name string ([typeinfo](https://github.com/gcc-mirror/gcc/blob/master/libstdc%2B%2B-v3/libsupc%2B%2B/typeinfo)) | Works even with duplicates **[tested]** |
| Same, libc++ on Linux and Intel macOS | Name address only ([typeinfo](https://github.com/llvm/llvm-project/blob/main/libcxx/include/typeinfo)) | Needs the type information merged |
| Same, libc++ on Apple Silicon | String comparison unless the type has hidden visibility, which makes copies in different libraries different types ([typeinfo](https://github.com/llvm/llvm-project/blob/main/libcxx/include/typeinfo)) | Needs default visibility |
| Same, MSVC | An "encoded value suitable for comparing" ([type_info](https://learn.microsoft.com/en-us/cpp/cpp/type-info-class)) | Behaviour across DLLs **[unverified]** |

GCC's advice is that any type thrown, or used in `dynamic_cast`, across libraries must have default visibility. If one object file sees it as hidden, the linker hides it everywhere ([GCC wiki](https://gcc.gnu.org/wiki/Visibility)).

aIDE uses `dynamic_cast` on its own types in a few places, such as `aide/src/applicationbuilder.cpp` and `aide/src/core/settings/keymap/keymappage.cpp`.

### aIDE today

- **Linux and macOS:** no visibility preset is set, so everything is exported, private classes included. Sharing works, but plugins can link against internals by accident. Hiding symbols would need an export macro on every public class.
- **Windows:** `cmake/StandardProjectSettings.cmake` sets `CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON`. It exports functions automatically, but *data* must be marked `__declspec(dllimport)` by the consumer, and in some cases so must whole classes with virtual functions ([CMake](https://cmake.org/cmake/help/latest/prop_tgt/WINDOWS_EXPORT_ALL_SYMBOLS.html)).
- `staticMetaObject` is such a data symbol ([qtmetamacros.h](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/kernel/qtmetamacros.h#L137)). Consumer code needs it for `connect(sender, &Class::signal, …)` and `findChild<T>()` ([qobject.h](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/kernel/qobject.h#L272)). So those uses, and `qobject_cast<Class*>`, are expected to fail to *link* from a Windows plugin for classes without an export macro **[inference; not run on Windows]**.
- Only the widgets library has an export macro (`AIDEWIDGETS_EXPORT`), and only on some classes. Public `Q_OBJECT` classes without one: `ToolWindowManagerInterface`, `AppearanceManager`, `MenuContainerInterface`, `NotificationManager`, `QtLogSink`, `SearchFilterWidget` and `SearchLineEdit`.
- CMake's [`GenerateExportHeader`](https://cmake.org/cmake/help/latest/module/GenerateExportHeader.html), already used for the widgets, is the usual way to add the macros. For static builds it needs the matching `…_STATIC_DEFINE`.

## 5. Detecting an incompatible build before running plugin code

Loading runs the plugin's static constructors, so a check made through an exported function or `instance()` is too late. Only the file and its metadata can be examined first.

| Fact | Checked for us? | Could be recorded in the metadata as |
| --- | --- | --- |
| Qt major/minor | Yes, but older minors pass | Full Qt version, for an exact match |
| Qt patch | No | Same |
| aIDE version | No | aIDE's version from the build |
| Debug/release | Windows only | Build type |
| Compiler | No | Compiler ID and version |
| Standard library | No | Library name, version and mode macros |
| Architecture | The system loader refuses a wrong one | – |

What "compatible compiler" means on each platform:

- **MSVC:** binaries from Visual Studio 2015 and later are compatible with one another, provided that the *linker* and the installed redistributable are at least as new as the newest input. `/GL` and `/LTCG` objects are not compatible across versions ([Microsoft](https://learn.microsoft.com/en-us/cpp/porting/binary-compat-2015-2017)). `_ITERATOR_DEBUG_LEVEL` switches iterator checking and defaults differ between debug and release ([Microsoft](https://learn.microsoft.com/en-us/cpp/standard-library/iterator-debug-level)); mixed levels are not safe between binaries **[unverified]**. The linker's mismatch check ([`detect_mismatch`](https://learn.microsoft.com/en-us/cpp/preprocessor/detect-mismatch)) works within one link, so it does not protect a DLL loaded at run time **[inference]**.
- **libstdc++:** `_GLIBCXX_USE_CXX11_ABI` selects one of two `std::string` and `std::list` layouts. A mismatch usually shows up as an undefined symbol, but not always: a class with a `std::string` member keeps its mangled name ([Dual ABI](https://gcc.gnu.org/onlinedocs/libstdc++/manual/using_dual_abi.html)). A plugin needing a newer libstdc++ than the one present is refused by the loader through symbol versions ([ABI policy](https://gcc.gnu.org/onlinedocs/libstdc++/manual/abi.html)).
- **libc++ and libstdc++:** different libraries with different layouts. They must not be mixed across a C++ interface **[inference]**. libc++'s vendor can also change layouts with ABI flags ([ABI guarantees](https://libcxx.llvm.org/ABIGuarantees.html)).
- **GCC and Clang** can be mixed on Linux when both use libstdc++ **[unverified]**, so an exact compiler match would refuse working plugins. A looser rule risks accepting broken ones. That is a trade-off for the deciding ticket.

Limits: the metadata is a declaration, not proof. It is only as good as the build that wrote it, which favours having aIDE's CMake helper generate it over having authors type it. `ResolveAllSymbolsHint` adds a useful second net: missing functions become a load error. It does not detect changed class layouts.

## 6. Finding a plugin's own dependent libraries

### Linux

- The loader searches `DT_RPATH` (if there is no `RUNPATH`), `LD_LIBRARY_PATH`, `DT_RUNPATH`, then the system cache and directories. `$ORIGIN` is the folder of the library that contains the entry. `RUNPATH` applies only to direct dependencies, so each dependent library needs its own ([ld.so(8)](https://man7.org/linux/man-pages/man8/ld.so.8.html)).
- CMake's install RPATH is empty by default; the build tree works because CMake sets a build RPATH there ([INSTALL_RPATH](https://cmake.org/cmake/help/latest/prop_tgt/INSTALL_RPATH.html)). A plugin that works when built can therefore fail once installed. `$ORIGIN` fixes that.
- Libraries already loaded, such as the application's Qt and aIDE, are reused if the library name matches **[unverified]**.

### Windows

- There is no RPATH. A DLL's dependencies are searched as if loaded by name alone, "even if the first DLL was loaded by specifying a full path": already loaded modules, the *application's* folder, system folders, the current folder, then `PATH` ([search order](https://learn.microsoft.com/en-us/windows/win32/dlls/dynamic-link-library-search-order)).
- Qt calls plain `LoadLibrary` ([qlibrary_win.cpp](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/plugin/qlibrary_win.cpp#L58)), also on the current development branch. **The plugin's own folder is therefore not searched.**
- Ways round it, all from the host: `SetDllDirectory`, or `SetDefaultDllDirectories` with `AddDllDirectory` (both change the search for the whole process), or loading the plugin first with `LoadLibraryEx` and `LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR` or `LOAD_WITH_ALTERED_SEARCH_PATH` ([LoadLibraryEx](https://learn.microsoft.com/en-us/windows/win32/api/libloaderapi/nf-libloaderapi-loadlibraryexw)). With the last, `QPluginLoader` would then find the module already loaded **[unverified]**. Otherwise the plugin must link its dependencies statically or install them next to the application.
- Already loaded modules are matched by file name, so two plugins shipping different versions of `foo.dll` get whichever loaded first **[inference]**.
- For builds, CMake's [`TARGET_RUNTIME_DLLS`](https://cmake.org/cmake/help/latest/manual/cmake-generator-expressions.7.html) lists the DLLs to copy.

### macOS

- Dependencies are stored as paths. `@loader_path` is the folder of the binary containing the entry, which Apple describes as useful for libraries embedded in a plugin; `@rpath` is looked up through the run paths of the binaries leading to the load ([dyld(1)](https://github.com/apple-oss-distributions/dyld/blob/main/doc/man/man1/dyld.1)).
- The plugin must refer to the *application's* Qt. Qt's guide changes the plugin's paths with `install_name_tool` to the frameworks in the bundle ([Qt for macOS deployment](https://doc.qt.io/qt-6/macos-deployment.html)). Otherwise two sets of Qt binaries can be loaded, which Qt warns about ([qobject.cpp](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/kernel/qobject.cpp#L1674)).
- In a bundle, plugins belong in `Contents/PlugIns/` and frameworks and dynamic libraries in `Contents/Frameworks/` ([Apple](https://developer.apple.com/documentation/bundleresources/placing-content-in-a-bundle)). Qt already adds the bundle's `PlugIns` folder to `libraryPaths()` ([qcoreapplication.cpp](https://github.com/qt/qtbase/blob/v6.10.2/src/corelib/kernel/qcoreapplication.cpp)).
- **Code signing.** Notarisation requires the hardened runtime ([Apple](https://developer.apple.com/documentation/security/hardened-runtime)). That turns on library validation: only libraries signed by Apple or with the *same Team ID* as the application are loaded. An application that loads other developers' plugins needs the `com.apple.security.cs.disable-library-validation` entitlement, and Gatekeeper then checks it more strictly ([Apple](https://developer.apple.com/documentation/bundleresources/entitlements/com.apple.security.cs.disable-library-validation)). Entitlements belong to the executable, so only the client can do this, not aIDE and not the plugin.
- Adding a plugin *inside* a signed bundle after signing invalidates its seal, so third-party plugins need a folder outside it **[unverified]**.

## 7. LGPL consequences

This is not legal advice. Qt's essential libraries are LGPLv3, some Qt modules are GPL only ([Qt obligations](https://www.qt.io/licensing/open-source-lgpl-obligations)); ADS is LGPL-2.1 ([README](https://github.com/githubuser0xFFFF/Qt-Advanced-Docking-System/blob/master/README.md)).

- **Plugin licence.** A plugin that links Qt dynamically is an "Application" in LGPLv3 terms; subclassing Qt classes counts as using the interface, not as deriving from the library ([LGPLv3 §0](https://www.gnu.org/licenses/lgpl-3.0.txt)). It can have any licence, including a proprietary one, on the conditions of §4: a notice, copies of the licences, no ban on reverse engineering for debugging modifications of the library, and a shared-library mechanism that works with a modified, interface-compatible Qt.
- **Who has the duties.** They fall on whoever conveys the work. A client that ships Qt has them already. A plugin author who ships a plugin separately, without Qt, conveys only their own binary. §3 (code from headers, beyond small inline functions and templates) then still asks for a notice and licence copies **[inference]**.
- **ADS.** Under ADR 0003 ADS is linked dynamically and never appears in a public aIDE header. A plugin that contributes a Tool Window through `ToolWindowManagerInterface` neither includes nor links ADS, so it takes on no ADS duties of its own **[inference]**. A plugin that uses ADS directly takes on LGPL-2.1 §6, which also accepts a shared-library mechanism ([LGPL-2.1](https://www.gnu.org/licenses/old-licenses/lgpl-2.1.txt)), and must use the application's ADS, not a second copy.
- **Linkage choices.** Making aIDE shared or static does not change this, as aIDE is MIT. Static Qt is ruled out for plugins anyway (section 1). With a shared aIDE, `AIDE_ALLOW_STATIC_ADS` would put ADS inside the aIDE library, and the client keeps the relinking duty **[inference]**.
- **Tension with the "exact Qt version" rule.** The LGPL requires that the user can run the work with a modified, interface-compatible library. A check against the Qt version *found at run time* would refuse every plugin after a user swaps in, say, a newer patch release. Comparing the plugin with the Qt version the *application was built with* avoids that **[inference]**.
- **Tension with macOS library validation.** A user who replaces Qt in a hardened application needs it signed with the application's Team ID, or the application re-signed **[inference]**. This exists without plugins, too.
- **GPL-only Qt modules.** A plugin using one brings GPL terms into the process. Whether that reaches the application is a legal question that was not researched **[unverified]**.

## Local experiment

A throwaway CMake project (not in the repository) was built on Linux with GCC 15.2 and Clang 21.1, both with libstdc++, glibc 2.43 and Qt 6.10.2. It had a small library with one `Q_OBJECT` class and one static counter, linked in several ways into an application and a plugin.

Results were the same for both compilers:

| Application | Plugin | Shared state | `qobject_cast` | `dynamic_cast`, `typeid` |
| --- | --- | --- | --- | --- |
| Static | Static | No | Fails | Work |
| Static, exported | Static | Yes | Works | Work |
| Static, exported, hidden visibility | Static | No | Fails | Work |
| Static, exported | Not linked | Yes | Works | Work |
| Static, exported | Not linked, calls a function the application does not use | Load error | – | – |
| Static, exported, whole archive | Same | Yes | Works | Work |
| Static, exported, hidden visibility | Not linked | Load error | – | – |
| Shared | Shared | Yes | Works | Work |

Unloading, with load hints cleared unless noted:

| Plugin | GCC | Clang |
| --- | --- | --- |
| Registers a meta type | Stays loaded | Unloaded |
| Same, default hints | Stays loaded | Stays loaded |
| Has a used `thread_local` with a destructor | Stays loaded | Stays loaded |
| Meta type looked up by name after unloading | Works, as the library is still there | Crashes |

## Open points

- Nothing was run on Windows or macOS. The points most worth a prototype are: linking to `staticMetaObject` of classes without an export macro on MSVC; `dynamic_cast` across DLLs; preloading with `LoadLibraryEx` before `QPluginLoader`; and loading a differently signed plugin in a hardened macOS application.
- Where third-party plugins live on macOS, and who documents the entitlement for clients.
- Whether two plugins may bring different versions of the same third-party DLL on Windows.
