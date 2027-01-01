# Themes and Styling

This chapter shows a client application how to change aIDE's look: writing a
**Theme**, defining **Client Tokens** for its own colours, adding **client
QSS**, and targeting aIDE's widgets through **styling hooks**. The
[Appearance](appearance.md) chapter covers the `AppearanceManager` itself
(built-in Themes, signals, icons, settings keys).

**Headers:**
- `aide/theme.hpp`, `aide/themetokens.hpp`, `aide/colorscheme.hpp`
- `aide/applicationconfig.hpp` (registration at startup)
- `aide/appearancemanager.hpp` (registration at runtime, token lookup)

---

## How aIDE styles the application

A Theme is a declared **Color Scheme** (Light or Dark), a set of **Design
Tokens** (colours and metrics) and an icon theme. On every apply, aIDE resolves
the active Theme's effective Design Tokens and generates from them:

1. the **application palette**, so widgets that paint from `palette()` (aIDE's
   and third-party ones) match, and
2. the **application style sheet**: aIDE's QSS followed by every client QSS, in
   registration order, with all `${token-name}` placeholders replaced by the
   token values.

Neither is derived from the other (see ADR 0004 in `docs/adr/`). Every token
has a kebab-case name, such as `accent`, `severity-error` or
`radius-control`; the full list with Light and Dark values is the
[design-system document](https://github.com/mrpilot2/aide/blob/main/docs/design-system.md).

| Kind | Names | Resolves to |
|---|---|---|
| Colour tokens | `window`, `base`, `alt-base`, `surface`, `surface-hover`, `border`, `control-border`, `text`, `text-muted`, `text-disabled`, `accent`, `selection`, `on-selection`, `tooltip`, `on-accent` | `#rrggbb` |
| Severity colours | `severity-info`, `severity-success`, `severity-warning`, `severity-error` | `#rrggbb` |
| Metric tokens | `space-xs`, `space-sm`, `space-md`, `space-lg`, `space-xl`, `space-2xl`, `space-3xl`, `radius-control`, `radius-popup`, `control-height`, `focus-width` | `Npx` |
| Client Tokens | whatever the client defines | `#rrggbb` |

Fonts are not Design Tokens: the body font family and size stay a user setting
(the Appearance settings page), and no Theme overrides them.

---

## Writing a Theme

`aide::Theme` is a plain aggregate:

```cpp
struct Theme
{
    QString                name;
    ColorScheme            colorScheme{ColorScheme::Light};
    ThemeColors            colors{};        // colour token overrides
    QHash<QString, QColor> clientColors{};  // Client Token overrides
    ThemeMetrics           metrics{};       // metric token overrides
    QString                iconThemeName;   // empty = bundled set for colorScheme
    QStringList            iconSearchPaths;
};
```

- **`colorScheme`** is declared, never guessed from colours. It selects the
  fallback values of every colour token the Theme leaves unset, the bundled
  icon set, and what `AppearanceManager::colorScheme()` reports.
- **`colors`** (`aide::ThemeColors`) has one `std::optional<QColor>` per
  colour token. Set only what differs; the rest falls back to aIDE's Light or
  Dark set.
- **`metrics`** (`aide::ThemeMetrics`) has one `std::optional<int>` (pixels)
  per metric token. Unset metrics use the shared defaults every Theme uses.
- **`clientColors`** overrides [Client Tokens](#client-tokens) by name.
- **`iconThemeName` / `iconSearchPaths`**: an empty name selects aIDE's
  bundled `aide-dark` / `aide-light` icons matching the Color Scheme. To ship
  your own icons, name the icon theme and add the resource prefix it lives
  under (layout: see [Icons](appearance.md#icons)).

A rounder, warmer Light Theme with its own icons:

```cpp
constexpr QRgb warmWindow{0xFAF5EC};
constexpr QRgb warmAccent{0xB5541C};
constexpr int  roundRadius{8};

aide::Theme warmTheme()
{
    return {.name          = "Warm",
            .colorScheme   = aide::ColorScheme::Light,
            .colors        = aide::ThemeColors{.window = QColor(warmWindow),
                                               .accent = QColor(warmAccent)},
            .metrics       = aide::ThemeMetrics{.radiusControl = roundRadius},
            .iconThemeName = "",
            .iconSearchPaths = {}};
}
```

!!! warning "Magic numbers"
    `dev` and `ci-static` builds treat `readability-magic-numbers` as an
    error, also inside designated initialisers. Give every colour and metric a
    named `constexpr`.

---

## Client Tokens

A **Client Token** is a Design Token the client defines for its own UI, with
one value per Color Scheme. It works in every Theme, including aIDE's built-in
Light, Dark and System Themes, without registering new Themes:

```cpp
config.defineToken("dps-bar", QColor(lightDpsBar), QColor(darkDpsBar));
```

A Theme can override it through `clientColors`; Themes that do not use the
value for their Color Scheme:

```cpp
theme.clientColors = {{"dps-bar", QColor(warmDpsBar)}};
```

The name must not collide with an aIDE Design Token or another Client Token. A
collision logs a warning and the definition is ignored; an override in
`clientColors` for a name that is not defined is ignored.

---

## Client QSS

Client QSS applies to every Theme. It is appended after aIDE's style sheet, so
it wins over aIDE's rules at equal specificity, and it can reference any aIDE
Design Token or Client Token:

```cpp
config.addStyleSheet(
    "QProgressBar#dpsBar::chunk { background: ${dps-bar}; "
    "border-radius: ${radius-control}; }");
```

Several calls add several sheets, applied in registration order. An unknown
placeholder (a typo such as `${acent}`) is left unresolved and logs a warning
on every apply; it never throws.

!!! tip "Prefer tokens over literals"
    A rule that names a colour literally looks the same in every Theme. Use an
    aIDE Design Token, or define a Client Token with a Light and a Dark value.

---

## Registering at startup

Register Client Tokens, client QSS and Themes on the `aide::ApplicationConfig`
you construct the `Application` from. They are all in place before the first
apply, so the persisted Theme (including one of yours) is applied once, with
your tokens and QSS, and no other Theme flashes up first:

```cpp
const aide::Application app(
    argc, argv,
    aide::ApplicationConfig{}
        .defineToken("dps-bar", QColor(lightDpsBar), QColor(darkDpsBar))
        .addStyleSheet("QProgressBar#dpsBar::chunk { background: ${dps-bar}; }")
        .registerTheme(warmTheme()));
```

### At runtime

The same three calls exist on `app.appearanceManager()` for contributions made
later, for example by a plugin: `defineToken()`, `addStyleSheet()` and
`registerTheme()`. Each re-applies the active Theme immediately and emits
`appearanceChanged()`. A Theme registered at runtime that is the persisted
choice is applied when it is registered. `registerTheme()` and `defineToken()`
return `false` when the name is in use: the first registration keeps it.

### Removing contributions

Themes, Client Tokens and style sheets added at runtime can be removed again:

```cpp
auto& appearance = app.appearanceManager();

appearance.defineToken("dps-bar", QColor(lightDpsBar), QColor(darkDpsBar));
const aide::StyleSheetHandle sheet = appearance.addStyleSheet(
    "QProgressBar#dpsBar::chunk { background: ${dps-bar}; }");
appearance.registerTheme(warmTheme());

// Later:
{
    const aide::AppearanceBatch batch{appearance};
    appearance.removeTheme("Warm");
    appearance.removeStyleSheet(sheet);
    appearance.removeToken("dps-bar");
} // the appearance is applied once, here
```

- **`removeTheme()`**: if the Theme is active, the System Theme is applied
  instead. The user's saved choice is kept, so the Theme is applied again once
  it is registered again, unless the user picked another one meanwhile.
  Built-in Themes can't be removed.
- **`removeStyleSheet()`** takes the handle `addStyleSheet()` returned. Style
  sheets registered on the `ApplicationConfig` have no handle and stay.
- **`removeToken()`** removes a Client Token, not an aIDE Design Token.

Each returns `false` if there was nothing to remove. On its own, each call
re-applies the active Theme if the change affects it. An `AppearanceBatch`
(`aide/appearancebatch.hpp`) puts that off until the batch is destroyed, which
also avoids warnings about a token that is removed before the style sheet using
it. It works the same for adding tokens and style sheets, and for registering
the user's saved Theme: it becomes active at once and is applied with the rest
at the end of the batch. aIDE applies what a plugin adds in `start()` this way,
so a plugin's saved Theme appears without a flash of another one.

A [Plugin](../plugins/index.md) adds Themes, Client Tokens and style sheets through
`PluginContext::appearance()`, and aIDE removes them in one batch when the
Plugin stops (see [Plugin Context](../plugins/writing-a-plugin.md#plugin-context)). A Plugin can't
switch the active Theme: that is the user's choice.

### Errors

The appearance API does not throw. A duplicate Theme name, a duplicate or
colliding Client Token, an unknown Theme name (`applyAppearance()`,
`addIconSearchPath()`), a removal of something that is not there or is built in,
and unknown QSS placeholders log a warning through aIDE's logger; the call is
ignored or the placeholder left as it is.

---

## Reading tokens when painting

Widgets that paint themselves read the active Theme's tokens by name and
repaint when the appearance changes:

```cpp
const auto& appearance = app.appearanceManager();
const QColor bar    = appearance.color("dps-bar");        // Client Token
const QColor accent = appearance.color("accent");         // aIDE token
const int    radius = appearance.metric("radius-control");
```

`color()` returns an invalid `QColor` and `metric()` returns 0 for an unknown
name, with a logged warning. `severityColor(type)` returns the `severity-*`
tokens. Connect to `appearanceChanged()` to repaint (see [Reacting to
appearance changes](appearance.md#reacting-to-appearance-changes)); the
application palette is updated before the signal is emitted, so widgets that
paint from `palette()` need nothing extra.

---

## Styling hooks on aIDE widgets

aIDE widgets set no local style sheets: all their styling is in the
application style sheet, and client QSS can restyle them through these stable
selectors.

| Selector | Widget |
|---|---|
| `QToolButton[aideRole="link"]` | Link-style buttons: Banner and NotificationBalloon actions, the GotItTooltip link |
| `QWidget#aideSeverityStripe[aideSeverity="…"]` | Coloured severity stripe of a Banner or NotificationBalloon |
| `QProgressBar#aideNotificationCountdown[aideSeverity="…"]` | NotificationBalloon countdown bar (style its `::chunk`) |
| `[aideSearchMatch="true"]` | Label, button or group box on a settings page that matches the settings search |
| `QTextBrowser#aideThirdPartyLicensesText` | Text of the third-party licenses dialog |

`aideSeverity` is one of `information`, `success`, `warning` or `error`.
For example, link buttons without underline and a muted countdown bar:

```css
QToolButton[aideRole="link"] { text-decoration: none; font-weight: 600; }
QProgressBar#aideNotificationCountdown::chunk { background-color: ${text-muted}; }
```

---

## The demo as a worked example

`demo::demoConfig()` in `demo/src/demosetup.cpp` uses all of the above:

- the **Demo Blue** Theme: a Light Color Scheme overriding the `window`,
  `alt-base` and `surface` tokens, with its own `demo-blue` icon theme;
- the Client Token **`demo-accent`** with a Light and a Dark value, overridden
  by Demo Blue through `clientColors`;
- a client QSS rule that gives the workspace description label
  (`QLabel#demoDescription`) a `demo-accent` left border and `text-muted`
  text, using the `space-xs` and `space-md` metrics.

Switch between System, Light, Dark and Demo Blue in **Settings → Appearance &
Behavior → Appearance** to see the token and the style sheet follow the Theme. The
`ut.aide.demo.application` tests check the same through the public API.

---

## Migrating from palette-based Themes

aIDE's Theme API changed incompatibly: `aide::Theme` no longer holds a
`QPalette`, and whether a Theme is light or dark is no longer measured from its
window colour. To port a Theme:

1. Replace `.palette` with `.colorScheme` (`Light` or `Dark`, whichever the
   old palette was).
2. Move the colours that differ from aIDE's set into `.colors`, mapping
   palette roles to tokens: `Window` → `window`, `Base` → `base`,
   `AlternateBase` → `alt-base`, `Button` → `surface`, `Text` /
   `WindowText` / `ButtonText` → `text`, `Highlight` → `selection`,
   `HighlightedText` → `on-selection`, `Link` → `accent`, `ToolTipBase` →
   `tooltip`, `PlaceholderText` → `text-muted`. Drop the rest; the defaults
   for the Color Scheme fill them in.
3. Register it on the `ApplicationConfig` instead of on the
   `AppearanceManager` after construction, so a persisted choice of it is
   restored at startup without a flash.
4. Replace code that caught `std::invalid_argument` from `registerTheme()`,
   `applyAppearance()` or `addIconSearchPath()`; these now log a warning.
5. Move local `setStyleSheet()` calls into client QSS, using tokens instead of
   literal colours.

---

## See also

- [Appearance](appearance.md): the `AppearanceManager`, built-in Themes,
  signals, icons and settings keys
- [ApplicationConfig](../fundamentals/application-config.md): the startup
  configuration the registrations are part of
- [Demo Application](../demo/walkthrough.md)
