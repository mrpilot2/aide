# Crash Recovery

For client developers: what happens at the next start when a Plugin crashed your application, how to decide about it yourself, and how users start without any Plugin.

**Headers:** `aide/crashsuspect.hpp`, `aide/applicationconfig.hpp`

---

## Crash Suspects

While aIDE runs a Plugin's code, a marker file names the Plugin. That covers every call aIDE makes into Plugin code, at startup, while the application runs and at shutdown:

| Entry point | Call |
|-------------|------|
| `Load` | Loading the library and creating the Plugin object |
| `Start` | `start()` |
| `CannotStopQuery` | `cannotStopReason()` |
| `Stop` | `stop()` and destroying the Plugin object |

If the application ends during such a call, because it crashed or the user killed a hanging process, the marker stays behind. The next `startPlugins()` handles it before it loads any Plugin:

- The Plugin is no longer installed: the marker is deleted, without a question.
- Another version is installed than the one that crashed: only logged, no question.
- Otherwise the Plugin is a **Crash Suspect**. One dialog lists all suspects, and the user decides for each:

| Choice | Effect |
|--------|--------|
| **Disable** (default) | Saved as the user's Enabled Choice |
| **Skip this time** | Not started in this session: "Not running — Skipped after a crash". Plugins that need it don't run either ("Not running — needs …") |
| **Keep enabled** | Starts as usual |

A Required Plugin can only be skipped (the default) or kept; a skipped one is among the Plugins `startPlugins()` returns. Only **Disable** is saved, and aIDE keeps no crash history.

Crashes in a Plugin's slots, timers or threads aren't attributed to it, because aIDE isn't calling into the Plugin then (see [Limits](limits.md#only-crashes-in-aides-calls-are-attributed)).

The dialog's **Help** button opens the section `crash-recovery` of the Help Topic `plugins`, when help is available and the Plugins settings page exists.

---

## Your own crash recovery handler

To decide yourself, for example in a dialog that fits your application or without asking in a kiosk setup, set a crash recovery handler. It replaces aIDE's dialog, receives every suspect, and returns one `aide::CrashDecision` per suspect, in the same order:

```cpp
#include <aide/crashsuspect.hpp>

config.setCrashRecoveryHandler([](const std::vector<aide::CrashSuspect>& suspects) {
    std::vector<aide::CrashDecision> decisions;
    for (const auto& suspect : suspects) {
        logCrash(suspect.id, suspect.version, suspect.entryPoint, suspect.time);
        decisions.push_back(suspect.required ? aide::CrashDecision::SkipThisTime
                                             : aide::CrashDecision::Disable);
    }
    return decisions;
});
```

Each `aide::CrashSuspect` has the Plugin ID, its name for the user, the version that crashed (the installed one), the `PluginEntryPoint`, the time in UTC, and whether it is a Required Plugin.

- A missing decision counts as the default: `Disable`, or `SkipThisTime` for a Required Plugin.
- `Disable` for a Required Plugin counts as `SkipThisTime`.
- If the handler throws, the defaults apply and an error is logged.

### The marker files

The markers are in `<AppLocalDataLocation>/plugin-markers/`. While aIDE runs a Plugin's code, `<pid>.json` holds one JSON object:

```json
{"pluginId": "com.acme.charts", "version": "1.2.0", "entryPoint": "start", "time": "2026-12-30T10:00:00.000Z"}
```

with the entry points `load`, `start`, `cannotStopReason` and `stop`. From its first call into a Plugin on, the process holds `<pid>.lock` with a `QLockFile`, so a marker of a process that still runs isn't stale. A clean exit removes both files. A crash handler of your own, for example one that writes a crash report, may read the marker of the crashed process to name the Plugin in its report, but must leave the file in place, so that the next start can ask about it.

---

## Start Without Plugins

When a Plugin keeps the application from starting at all, Start Without Plugins helps the user back in: no Plugin is loaded, Required Plugins included. aIDE reads no command-line arguments, so offer it through an option of your own:

```cpp
int main(int argc, char* argv[])
{
    aide::Application::setOrganizationName("Example");
    aide::Application::setApplicationName("MyApplication");

    aide::ApplicationConfig config = myapplication::config();

    // Before constructing Application, which is a QApplication: read argv directly.
    const std::span args(argv, static_cast<std::size_t>(argc));
    if (std::ranges::any_of(args, [](const char* arg) {
            return std::string_view(arg) == "--no-plugins";
        })) {
        config.setStartWithoutPlugins(true);
    }

    aide::Application app(argc, argv, config);
    // ...
}
```

The environment variable `AIDE_DISABLE_PLUGINS=1` does the same, whatever you set, so a user can always start without Plugins, also from a desktop shortcut:

```bash
AIDE_DISABLE_PLUGINS=1 myapplication
```

In such a session:

- `startPlugins()` loads no Plugin and returns every Required Plugin with the reason "Started without plugins";
- no Enabled Choice changes;
- stale crash markers are deleted without asking;
- the Plugins settings page shows a banner, and the choices the user changes there are marked "restart required".

Tell your users about the option in your End-User Help; aIDE's `plugins.md` page describes Start Without Plugins and the crash dialog in neutral terms, but can't know the name of your option.
