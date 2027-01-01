# Limits

For client developers and Plugin authors: what the plugin system doesn't handle, and how to work around it. None of these is detected or prevented by aIDE.

---

## Library version conflicts

All libraries in a process share one namespace of library names, and of exported symbols on Linux. If your application or another Plugin has already loaded a library of the same name as one your Plugin brings, such as a different version of a JSON or compression library, yours may not be used, whatever its version. Whichever loads first wins; aIDE doesn't notice.

**Workaround:** link third-party libraries into your Plugin statically, with hidden symbols (`-fvisibility=hidden`, CMake's `CXX_VISIBILITY_PRESET hidden` and `VISIBILITY_INLINES_HIDDEN ON`). Never bring your own Qt, aIDE, spdlog or fmt: Plugins use the application's copies, and the application logs a warning if it finds one in a Plugin's folder.

## macOS library validation

A notarised macOS application runs with the hardened runtime, whose library validation loads only libraries signed by Apple or with the application's Team ID. Plugins signed by other developers are refused, and they fail with the system's text.

**Workaround:** the client adds the entitlement `com.apple.security.cs.disable-library-validation` to its executable, and puts the Install Location for third-party Plugins outside the signed bundle, because adding files to a bundle after signing breaks its seal. Plugins the client signs itself can live in `Contents/PlugIns`. See [macOS signing and library validation](enabling.md#macos-signing-and-library-validation).

## Translating under another class's context

A Plugin's translations are installed for the whole application while it runs, like any `QTranslator`. They are meant to cover the Plugin's own translation contexts, but nothing stops a Plugin from shipping translations under another class's context, for example one of aIDE or of the application, and so changing texts that aren't its own.

**Workaround:** none is needed for well-behaved Plugins: use `tr()` in your own classes, whose names give your own contexts. Treat such overrides like any other behaviour of trusted code (see [Plugins are trusted code](#plugins-are-trusted-code)).

## Libraries are never unloaded

Disabling a Plugin calls `stop()` and destroys its object, but its library stays loaded until the application exits ([ADR 0006](https://github.com/mrpilot2/aide/blob/main/docs/adr/0006-disabling-a-plugin-never-unloads-its-library.md)). So static and global variables keep their values when the user enables the Plugin again, and its static constructors don't run again. An updated library is used only after a restart.

**Workaround:** keep state in members of the Plugin class, which `start()` gets fresh each time, not in statics. Reset what must be static in `start()` or `stop()`.

## No stable binary interface

A Plugin runs only with the exact aIDE, Qt, spdlog and fmt it was built against, and with the same C++ ABI and standard library settings (see [Compatibility](plugin-sdk.md#compatibility)). Every change of them needs the Plugins rebuilt; aIDE lists older Plugins as Incompatible and never runs their code.

**Workaround:** rebuild and release Plugins with each release of the application they target, or with each change of its Plugin API Version (see [Choosing a Plugin API Version](plugin-sdk.md#choosing-a-plugin-api-version)).

## MSVC Debug and Release

On Windows, the Debug and the Release C++ runtime are different libraries with different layouts of standard types, so a Debug Plugin doesn't run in a Release application, and the other way round: it is Incompatible.

**Workaround:** build Plugins in the configuration of the application they run in. To debug a Plugin in a Release application, build it as RelWithDebInfo, which uses the Release runtime and still has debug information.

## A static aIDE has no plugin system

Plugins need aIDE and Qt as shared libraries ([ADR 0005](https://github.com/mrpilot2/aide/blob/main/docs/adr/0005-plugin-system-requires-shared-aide.md)). With a static aIDE, `ApplicationConfig::isAvailable(Feature::Plugins)` is `false`, enabling the feature only logs a warning, and the Plugin CMake helpers stop with an error.

**Workaround:** build aIDE with `BUILD_SHARED_LIBS=ON` (the `*-shared-*` presets) if your application takes Plugins.

## Only crashes in aIDE's calls are attributed

aIDE names a [Crash Suspect](crash-recovery.md) only when the application ended while aIDE itself was calling into Plugin code: loading it, `start()`, `cannotStopReason()` or `stop()`. A crash in a Plugin's slot, timer, event handler or thread happens while aIDE isn't calling into the Plugin, so it isn't attributed to any Plugin, and the next start asks nothing. A hang the user ends by killing the process counts as a crash if it happened during such a call.

**Workaround:** a crash handler of the client's own can name the likely Plugin from its stack trace. To get back in after any crash, users can [start without Plugins](crash-recovery.md#start-without-plugins) and disable the Plugin on the Plugins settings page.

## Plugins are trusted code

A Plugin is a native library in your application's process. It can do anything your application can: read and write the user's files, reach the network, call `qApp`, change other objects in memory, or crash the process. aIDE checks that a Plugin fits the application before it runs it, not whether it is safe. There is no sandbox, no permission system and no signature check.

**Workaround:** the client decides which Plugins can run: through the Install Locations it names, `setPluginLocationsFromEnvironment(false)`, a [Plugin filter](enabling.md#which-plugins-run), and on macOS through library validation. Users should install Plugins only from sources they trust.
