# SettingsInterface

`aide::SettingsInterface` is the abstraction over `QSettings`. It is used throughout aIDE and your application to read and write persistent key-value data addressed by `HierarchicalId`.

**Header:** `aide/settingsinterface.hpp`

---

## The two settings stores

aIDE maintains two separate `SettingsInterface` instances, accessible via `aide::AideSettingsProvider`:

| Store | Accessor | Use for | aIDE stores here |
|---|---|---|---|
| **Versionable** | `AideSettingsProvider::versionableSettings()` | User preferences: settings worth backing up, sharing or putting under version control | Theme and font, Keymap, notification settings |
| **Unversionable** | `AideSettingsProvider::unversionableSettings()` | Machine-specific UI state that is of no use elsewhere | Window geometry, Tool Window arrangement and layouts, settings search history |

They are two separate `QSettings` stores: the versionable one uses your application name, the unversionable one the application name with `_unversionable` appended. aIDE never resets either of them on an upgrade.

```cpp
#include <aide/aidesettingsprovider.hpp>

auto prefs   = aide::AideSettingsProvider::versionableSettings();
auto uiState = aide::AideSettingsProvider::unversionableSettings();
```

Both are `shared_ptr<aide::SettingsInterface>`, available once `aide::Application` is constructed.

---

## Reading and writing values

Keys are `HierarchicalId`s; values are `QVariant`:

```cpp
auto settings = aide::AideSettingsProvider::versionableSettings();

// Write
settings->setValue(
    aide::HierarchicalId("MyApp")("Editor")("fontSize"), 14);

// Read (an invalid QVariant if the key is absent)
QVariant raw = settings->value(
    aide::HierarchicalId("MyApp")("Editor")("fontSize"));

// Read with default
int fontSize = settings->value(
    aide::HierarchicalId("MyApp")("Editor")("fontSize"),
    12).toInt();
```

### Removing a key

```cpp
settings->removeKey(aide::HierarchicalId("MyApp")("Editor")("fontSize"));
```

---

## Saving and loading

`setValue()` takes effect immediately for later `value()` calls, and `QSettings` writes changes to disk by itself, at the latest when the application quits. You generally do not need `save()` and `load()`; both synchronise the store with its file right away:

```cpp
settings->save();  // e.g. after a change that must survive a crash
settings->load();  // e.g. to pick up changes made by another process
```

---

## Using settings in a SettingsPage

Accept a `shared_ptr<SettingsInterface>` in your `SettingsPage` constructor, read from it in `reset()` and write to it in `apply()`. [Adding Settings Pages](adding-settings-pages.md#implementing-a-settingspage) shows a complete page.
