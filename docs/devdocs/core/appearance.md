# Appearance

aIDE manages the application's **theme** (color palette), **font**, and **icon theme** through a single component, `aide::AppearanceManager`. It ships with three built-in themes — **System**, **Light**, and **Dark** — automatically follows the operating system's dark/light mode, persists the user's choice across runs, and exposes a ready-made **Appearance** settings page.

Writing Themes, defining Client Tokens, adding client QSS and the styling hooks on aIDE widgets are covered in [Themes and Styling](themes.md).

**Headers:**
- `aide/appearancemanager.hpp`
- `aide/theme.hpp`
- `aide/colorscheme.hpp`

---

## Overview

`AppearanceManager` is owned by `ApplicationBuilder` and is constructed automatically — you never instantiate it yourself. Access it through the `Application`:

```cpp
aide::AppearanceManager& appearance = app.appearanceManager();
```

On construction it:

1. Registers the three built-in themes (`System`, `Light`, `Dark`), then the Client Tokens, client QSS and Themes passed to the `ApplicationConfig` (see [Registering a custom theme](#registering-a-custom-theme)).
2. Restores the last-used theme, font family, and font size from the settings store (defaulting to `System` and the current application font).
3. Applies that palette, style sheet, icon theme, and font to the running `QApplication`, once.

The builder also registers the [Appearance settings page](#the-appearance-settings-page) and connects the manager's `appearanceChanged()` signal to the main window's icon refresh, so theme changes made by the user take effect immediately.

---

## Themes

A theme is a plain aggregate, `aide::Theme`:

```cpp
struct Theme
{
    QString     name;            // unique, shown in the settings combo box
    ColorScheme colorScheme;     // declared Light or Dark
    ThemeColors colors;          // colour Design Token overrides
    QHash<QString, QColor> clientColors; // Client Token overrides
    ThemeMetrics metrics;        // metric Design Token overrides
    QString     iconThemeName;   // QIcon::setThemeName() value; empty = bundled set
    QStringList iconSearchPaths; // QIcon::setThemeSearchPaths() value
};
```

A Theme declares its Color Scheme and overrides only the colour Design Tokens it wants (`aide::ThemeColors`, one `std::optional<QColor>` per token, see `<aide/themetokens.hpp>`) and, through `aide::ThemeMetrics`, metric tokens. Every colour token it leaves unset falls back to aIDE's built-in value for the declared Color Scheme. From the effective tokens aIDE generates both the application palette and the application style sheet. An empty `iconThemeName` selects the bundled icon set matching the Color Scheme.

### Built-in themes

| Name | Design Tokens | Icon theme | Behaviour |
|---|---|---|---|
| **System** | Light or Dark tokens per OS preference (Light when the OS reports none) | follows the resolved Color Scheme | Follows the OS and reacts to runtime dark/light switches |
| **Light** | Light tokens | `aide-dark` (dark icons on light background) | Fixed light appearance |
| **Dark** | Dark tokens | `aide-light` (light icons on dark background) | Fixed dark appearance |

!!! note
    The icon theme is intentionally the *opposite* tone of the Color Scheme: a light UI needs dark icons for contrast, and vice versa. The Color Scheme is always declared (for **System**: the OS preference), never guessed from colours.

### Registering a custom theme

Register your Themes, Client Tokens and client QSS on the `ApplicationConfig` you build the `Application` from. They are all in place at the first apply, so a persisted choice of a custom Theme is applied once at startup, without first showing another Theme:

```cpp
constexpr QRgb blueWindow{0xDCEBFF};
constexpr QRgb blueSurface{0xC8DCFF};

const aide::Application app(
    argc, argv,
    aide::ApplicationConfig{}
        .defineToken("dps-bar", QColor(lightDpsBar), QColor(darkDpsBar))
        .addStyleSheet("QLabel#dps { background: ${dps-bar}; }")
        .registerTheme(
            {.name            = "Demo Blue",
             .colorScheme     = aide::ColorScheme::Light,
             .colors          = aide::ThemeColors{.window  = QColor(blueWindow),
                                                  .surface = QColor(blueSurface)},
             .iconThemeName   = "",
             .iconSearchPaths = {}}));
```

The same calls exist on `app.appearanceManager()` (`defineToken()`, `addStyleSheet()`, `registerTheme()`) for contributions made later, e.g. by Plugins: each takes effect immediately. A Theme registered there after startup is still applied if it is the persisted choice. Each has a counterpart that removes the contribution again; see [Removing contributions](themes.md#removing-contributions). [Plugins](../plugins/index.md) make these calls through `PluginContext::appearance()`, and aIDE removes what they added when they stop.

The active Theme's token values can be read with `color("accent")` (an invalid `QColor` for an unknown name) and `metric("radius-control")` (0 for an unknown name); `severityColor()` returns the `severity-*` tokens.

Registered themes appear automatically in the Appearance settings page combo box. Registering a theme whose `name` already exists logs a warning and keeps the first one. See [Themes and Styling](themes.md) for the full set of Theme fields, Client Tokens, client QSS and styling hooks.

!!! warning "Magic numbers"
    `dev` and `ci-static` builds treat `readability-magic-numbers` as an error. Extract every `QColor` component into a named `constexpr` before it appears in source. See *Common pitfalls* in `CLAUDE.md`.

---

## Following the OS color scheme

When the active theme is **System**, `AppearanceManager` connects to `QStyleHints::colorSchemeChanged`. If the user switches their OS between light and dark mode while the app is running, the palette and icon theme are re-applied live and the appropriate signals are emitted.

The connection is wired up only while **System** is active; selecting a fixed theme disconnects it.

---

## Reacting to appearance changes

`AppearanceManager` emits these signals:

| Signal | Emitted when |
|---|---|
| `colorSchemeChanged(aide::ColorScheme)` | the resolved light/dark scheme actually flips |
| `appearanceChanged()` | any time the theme, font, or icon settings are applied |
| `themesChanged()` | a Theme was registered or removed; `themeNames()` has the new list |

`aide::ColorScheme` is a simple enum:

```cpp
enum class ColorScheme { Light, Dark };
```

Connect to `colorSchemeChanged` when your application has its own resources that depend on the light/dark tone — for example a second icon set:

```cpp
QObject::connect(
    &app.appearanceManager(), &aide::AppearanceManager::colorSchemeChanged,
    &reactor, &ColorSchemeReactor::onColorSchemeChanged);
```

See `demo/src/colorschemereactor.hpp` for a worked example.

---

## Querying and applying appearance

```cpp
QStringList    themeNames();       // all registered theme names
QString        activeThemeName();  // currently applied theme
QFont          activeFont();       // currently applied font
ColorScheme    colorScheme();      // resolved Light/Dark of the active theme

void applyAppearance(const QString& themeName,
                     const QString& fontFamily,
                     int fontSizePoints);
void applyFont(const QString& fontFamily, int fontSizePoints);
```

`applyAppearance()` is the single entry point that changes the running appearance. It:

1. Looks up the theme (an unknown name logs a warning and keeps the active theme).
2. Sets the application palette, style sheet, icon theme, and font.
3. Persists the theme, font family, and font size to settings.
4. Emits `colorSchemeChanged` (only if the scheme flipped) and `appearanceChanged`.

`applyFont()` changes and persists only the font. It doesn't count as picking a theme: if the saved theme isn't registered at the moment and **System** stands in for it, the saved theme stays the user's choice.

You rarely call these directly — the Appearance settings page does it for you — but they are available for programmatic theme switching.

---

## Icons

`AppearanceManager` drives Qt's icon theme system via `QIcon::setThemeName()` and `QIcon::setThemeSearchPaths()`. aIDE bundles two icon themes, `aide-light` and `aide-dark`, under the `:/aide/icons` resource prefix.

To add your own icons for a theme, append a search path:

```cpp
app.appearanceManager().addIconSearchPath("System", ":/myapp/icons/dark");
```

For `QIcon::fromTheme()` to resolve icons from an embedded `.qrc`, the resource layout must be:

```
<qrc-prefix>/<theme-name>/index.theme
<qrc-prefix>/<theme-name>/scalable/<category>/<icon-name>.svg
```

where `<qrc-prefix>` matches the path passed to `addIconSearchPath()`. When the appearance changes, the main window's existing `QAction` icons are re-resolved automatically (the builder connects `appearanceChanged()` to `MainWindow::refreshIcons()`).

---

## The Appearance settings page

`ApplicationBuilder` registers `aide::gui::AppearancePage` into the [settings dialog](settings/adding-settings-pages.md) automatically — it appears under **Appearance & Behavior → Appearance**. The page lets the user choose:

- the **theme** (any registered theme, including custom ones),
- the **font family** (via a `QFontComboBox`),
- the **font size** (via a `QSpinBox`).

Clicking **Apply** or **OK** calls `applyAppearance()`, or `applyFont()` if the theme wasn't changed, which persists the choice and updates the live application. Because the page is registered before `exec()`, it is always present — you do not need to add it yourself.

---

## Settings keys

Appearance state is stored under the `Appearance` group using `versionableSettings()`:

| Key | Type | Default |
|---|---|---|
| `Appearance/Theme` | `QString` | `"System"` |
| `Appearance/Font/Family` | `QString` | current application font family |
| `Appearance/Font/Size` | `int` | current application font point size |

---

## See also

- [Adding Settings Pages](settings/adding-settings-pages.md) — how the Appearance page fits into the settings tree
- [Main Window](../ui/main-window.md) — icon refresh on appearance changes
- [Themes and Styling](themes.md) — writing Themes, Client Tokens, client QSS, styling hooks
- [Demo Application](../demo/walkthrough.md) — registers a *Demo Blue* theme, a Client Token and client QSS, and reacts to OS scheme changes
