# Running and Debugging

For Plugin authors: how to run a Plugin from its build folder in the real application, debug it, and find out why it doesn't run.

---

## Running your build in the application

1. **Install the application** of the release whose Plugin SDK you build against, or build it yourself. A Plugin runs only in that release (see [Compatibility](writing-a-plugin.md#compatibility)).
2. **Build the Plugin** in a configuration that fits the application. On Linux and macOS any build type does, unless the application's documentation says otherwise. On Windows use Release or RelWithDebInfo for a Release application, see [RelWithDebInfo on Windows](#relwithdebinfo-on-windows).
3. **Point the application at your build folder.** `aide_add_plugin()` writes the Plugin to `<build folder>/plugins/<Plugin ID>/`, so `<build folder>/plugins` is an Install Location. Set the environment variable `AIDE_PLUGIN_LOCATIONS` to it:

    ```bash
    AIDE_PLUGIN_LOCATIONS="$PWD/build/plugins" /opt/myapplication/bin/myapplication
    ```

    ```powershell
    $env:AIDE_PLUGIN_LOCATIONS = "$PWD\build\plugins"
    & "C:\Program Files\MyApplication\myapplication.exe"
    ```

    Several folders are separated like those in `PATH` (`:`, or `;` on Windows). They come **before** the application's own Install Locations, so your build wins over an installed copy of the same Plugin, which is then only logged.
4. **Enable the Plugin** on the **Plugins** settings page, if the application disables it by default. It starts at once, unless it declares [`requiresRestart`](writing-a-plugin.md#requiresrestart).
5. **After a rebuild, restart the application.** Libraries are never unloaded, so a Plugin rebuilt while the application runs is used only at the next start (see [Limits](limits.md#libraries-are-never-unloaded)).

If the application turned the environment variable off (`setPluginLocationsFromEnvironment(false)`), copy the Plugin's folder into one of its Install Locations instead, or write it there with `aide_add_plugin(… OUTPUT_DIRECTORY …)`.

A run target lets every IDE and the command line start the application this way:

```cmake
set(MYAPPLICATION_EXECUTABLE "" CACHE FILEPATH "The application to run the Plugin in")
if(MYAPPLICATION_EXECUTABLE)
  add_custom_target(
    run_myplugin
    COMMAND "${CMAKE_COMMAND}" -E env "AIDE_PLUGIN_LOCATIONS=${CMAKE_BINARY_DIR}/plugins"
            "${MYAPPLICATION_EXECUTABLE}"
    DEPENDS myplugin
    USES_TERMINAL
  )
endif()
```

---

## Seeing what happened

- **The Plugins settings page** shows the Plugin's [Plugin State](index.md#plugin-states) and its reason, and the library path it loaded, so you can check it is your build.
- **The log file** of the application (see [Log file location](../core/logging.md#log-file-location)) has a line for each folder from `AIDE_PLUGIN_LOCATIONS`, each Plugin found, each copy ignored, each Plugin that doesn't run with the reason, and how long each `start()` and `stop()` took. An Incompatible Plugin's line names every difference with the expected and the found value.
- **Your own logger** (`context.logger()`) writes to the same file, with the Plugin ID as its name.

| The Plugin is | Look at |
|---------------|---------|
| Not listed | The folder layout: the Plugin's library must be in a folder of its own, directly inside the Install Location, and the log must name that Install Location |
| Invalid | The reason: `plugin.json`, or two Plugins in one folder after an update left an old library behind |
| Incompatible | The log's differences; rebuild against the Plugin SDK of the application's release, in a fitting configuration |
| Not running | Disabled, or a required dependency doesn't run: the reason names it |
| Failed | The reason from `start()`, an exception, or the system's text for a library that doesn't load, see [Finding missing libraries](#finding-missing-libraries) |

---

## Debugging

Start the application under the debugger, with `AIDE_PLUGIN_LOCATIONS` set. The Plugin's library is loaded only while the application starts its Plugins, so breakpoints in it bind then:

- **gdb** asks whether to make a breakpoint pending on a library not yet loaded; answer yes, or `set breakpoint pending on`.
- **lldb** and the **Visual Studio** debugger bind them when the library loads.

A good first breakpoint is your `start()`. If it is never hit, the Plugin didn't get that far: see [Seeing what happened](#seeing-what-happened). If the application crashed in your code during start, the next start asks what to do with the Plugin, as a [Crash Suspect](crash-recovery.md); set `AIDE_DISABLE_PLUGINS=1` to start without any Plugin.

### CLion

**Run | Edit Configurations… | + | CMake Application**:

| Field | Value |
|-------|-------|
| Target | `myplugin`, so the Plugin is built before each run |
| Executable | The application, such as `/opt/myapplication/bin/myapplication` |
| Environment variables | `AIDE_PLUGIN_LOCATIONS=<build folder>/plugins`, such as `/home/me/myplugin/cmake-build-debug/plugins` |

Run or debug that configuration. With several CMake profiles, each has its own build folder, so give each its own configuration.

### VS Code

With the CMake Tools and C/C++ extensions, add to `.vscode/launch.json`, then build with CMake Tools and start the configuration:

```json
{
  "version": "0.2.0",
  "configurations": [
    {
      "name": "MyApplication with my Plugin",
      "type": "cppdbg",
      "request": "launch",
      "program": "/opt/myapplication/bin/myapplication",
      "cwd": "${workspaceFolder}",
      "environment": [
        { "name": "AIDE_PLUGIN_LOCATIONS", "value": "${command:cmake.buildDirectory}/plugins" }
      ],
      "MIMode": "gdb"
    },
    {
      "name": "MyApplication with my Plugin (Windows)",
      "type": "cppvsdbg",
      "request": "launch",
      "program": "C:/Program Files/MyApplication/myapplication.exe",
      "cwd": "${workspaceFolder}",
      "environment": [
        { "name": "AIDE_PLUGIN_LOCATIONS", "value": "${command:cmake.buildDirectory}/plugins" }
      ]
    }
  ]
}
```

On macOS use `"MIMode": "lldb"`.

### Visual Studio

With a Visual Studio solution generated by CMake (`-G "Visual Studio 17 2022"`), set the Plugin target's debugging command in CMake, then make it the startup project and press F5:

```cmake
set_target_properties(
  myplugin
  PROPERTIES
    VS_DEBUGGER_COMMAND "C:/Program Files/MyApplication/myapplication.exe"
    VS_DEBUGGER_ENVIRONMENT "AIDE_PLUGIN_LOCATIONS=${CMAKE_BINARY_DIR}/plugins"
)
```

The same is under the project's **Properties | Debugging** (**Command** and **Environment**). When you open the folder as a CMake project instead, put the executable and the environment variable into the target's launch configuration (**Debug | Debug and Launch Settings**).

### RelWithDebInfo on Windows

On Windows, the Debug and the Release C++ runtime are different libraries with different layouts of standard types, so a Plugin must use the runtime of the application. The Plugin's build stops if its runtime or `_ITERATOR_DEBUG_LEVEL` differs from aIDE's, and the application lists such a Plugin as Incompatible (see [Limits](limits.md#msvc-debug-and-release)).

To debug a Plugin in a Release application, build it as **RelWithDebInfo**: it uses the Release runtime and still writes debug information (`.pdb`). Optimised code can be hard to step through; turn off optimisation for the Plugin only, which keeps the Release runtime:

```cmake
target_compile_options(myplugin PRIVATE $<$<CONFIG:RelWithDebInfo>:/Od /Ob0>)
```

A Debug Plugin needs a Debug build of the application, with a Debug aIDE and Qt; ask the application's makers whether they provide one.

---

## Environment variables

| Variable | Effect |
|----------|--------|
| `AIDE_PLUGIN_LOCATIONS` | Install Locations before the application's own, separated like `PATH`; relative ones are relative to the application's folder. Ignored if the application turned it off, and by the [Plugin Test Host](testing.md) |
| `AIDE_DISABLE_PLUGINS=1` | [Start Without Plugins](crash-recovery.md#start-without-plugins): no Plugin is loaded |
| `QT_DEBUG_PLUGINS=1` | Qt prints what it does while it loads the Plugin's library, with the system's error, to standard error, or to the debugger's output on Windows |
| `QT_QPA_PLATFORM` | The Qt platform plugin; the Plugin Test Host uses `offscreen` unless it is set |
| `LD_DEBUG=libs` | Linux: the dynamic linker prints how it searches for and loads each library |
| `DYLD_PRINT_LIBRARIES=1` | macOS: dyld prints each library it loads; ignored in applications with the hardened runtime |

---

## Finding missing libraries

A Plugin whose library doesn't load is Failed with the system's text. If it needs a library that isn't found, list what it needs:

| Platform | Tool | Look for |
|----------|------|----------|
| Linux | `ldd <build folder>/plugins/com.acme.myplugin/libcom.acme.myplugin.so` | `not found` |
| macOS | `otool -L …/libcom.acme.myplugin.dylib`, and `otool -l` for the run path (`LC_RPATH`) | Libraries with `@rpath/…` that aren't next to the Plugin or in the application |
| Windows | [Dependencies](https://github.com/lucasg/Dependencies) (`DependenciesGui.exe`, or `Dependencies.exe -modules com.acme.myplugin.dll`) | Missing DLLs; Windows doesn't name them in its error text |

- Qt, aIDE, spdlog and fmt come from the application, which has already loaded them: they may be shown as missing when you look at the Plugin alone, and that is fine. Never copy them next to the Plugin.
- Your own shared libraries belong next to the Plugin. In the build folder on Windows, put them there yourself, for example with `RUNTIME_OUTPUT_DIRECTORY`; installed, [`aide_install_plugin(… LIBRARIES …)`](writing-a-plugin.md#installing-a-plugin) does it on every platform.
- On macOS, a refused signature is also the system's text; see [macOS signing and library validation](enabling.md#macos-signing-and-library-validation).
