# aIDE Design System

Product context: aIDE is a platform for IDE-like desktop applications. People
work in it all day, mostly with the keyboard. The visual language therefore
aims for **calm, quiet, focused** — low-saturation surfaces, one restrained
accent, no decorative motion, and unmistakable keyboard focus.

Generated with the ui-ux-pro-max search tool (developer-tool / IDE profile,
density 8, motion 2, variance 2), then tuned by hand: the tool's neon-green
"hacker" accent was replaced by a desaturated blue, because saturated colour
on large surfaces is tiring over an eight-hour day.

The Design Tokens below are implemented in `aide/src/core/appearance/designtokens.hpp`
(Light and Dark colour sets, the shared metric defaults, fonts, the
token→palette-role mapping) and `aide/src/core/res/style/aide.qss` (aIDE's
application-wide Qt style sheet). On every apply `AppearanceManager` resolves
the active Theme's effective tokens and generates **both** the application
palette and the style sheet from them (see
`docs/adr/0004-design-tokens-drive-stylesheet-and-palette.md`). The public
token types are `aide::ColorTokenSet` / `aide::MetricTokenSet` in
`aide/src/include/aide/themetokens.hpp`.

**Token names.** Each token has a kebab-case name, given in the tables below.
The same name is used in QSS placeholders (`${accent}`, `${radius-control}`),
in `AppearanceManager::color()` / `metric()` and in the Developer Guide
chapter *Themes and Styling*. Colour tokens resolve to `#rrggbb`, metric
tokens to `Npx`. A Theme overrides any of them; unset colour tokens fall back
to the set for the Theme's declared Color Scheme, unset metric tokens to the
shared defaults. Client Tokens (defined by a client application) use the same
placeholder syntax.

## 1. Style

**Quiet Utility** — flat, low-contrast surfaces separated by 1 px hairlines
instead of shadows; compact density; 4 px corner radius; no gradients, no
animation beyond a ≤150 ms colour fade. Information density is high but
whitespace is used to group, not to decorate.

## 2. Colour palette

Neutrals carry a slight blue tint so that the app feels cool and settled
rather than grey and clinical. All text pairs meet WCAG AA (≥ 4.5:1) — values
are measured contrast ratios.

| Token | Dark | Light | Use |
|-------|------|-------|-----|
| `window` | `#1B1F27` | `#F3F4F7` | window / panel background |
| `base` | `#14171D` | `#FFFFFF` | editors, trees, tables, inputs |
| `alt-base` | `#1F242D` | `#F6F7FA` | alternate rows |
| `surface` | `#232833` | `#E9ECF1` | buttons, toolbars, cards |
| `surface-hover` | `#2C3442` | `#DDE2EA` | hovered controls |
| `border` | `#343B49` | `#CBD1DB` | hairlines, separators, panel edges |
| `control-border` | `#5B6577` (3.1:1) | `#8791A1` (3.2:1) | checkbox / radio outlines (WCAG 1.4.11 non-text 3:1) |
| `text` | `#E6E9EF` (13.6:1) | `#1F2430` (14.1:1) | primary text |
| `text-muted` | `#A3ADBD` (7.3:1) | `#566073` (5.8:1) | secondary text, captions |
| `text-disabled` | `#6F7A8C` | `#7B8494` | disabled only (exempt from AA) |
| `accent` | `#7FB0E8` (7.3:1) | `#2A62A6` (6.2:1) | links, focus ring, primary button |
| `selection` | `#3A6EA5` | `#2A62A6` | selected rows / highlight |
| `on-selection` | `#F4F7FB` (4.9:1) | `#FFFFFF` (6.2:1) | text on selection |
| `tooltip` | `#2C3442` | `#FFFBE6` | tooltip background |
| `on-accent` | `#0F1420` | `#FFFFFF` | text on an `accent` fill (primary button) |

### Severity colours

| Token | Dark | Light | Use |
|-------|------|-------|-----|
| `severity-info` | `#548AF7` | `#3574F0` | information notifications, banners |
| `severity-success` | `#5FAD65` | `#369650` | success notifications, banners |
| `severity-warning` | `#CBA64D` | `#B88400` | warning notifications, banners |
| `severity-error` | `#E0707A` | `#DB5860` | error notifications, banners, destructive text |

`AppearanceManager::severityColor()` returns these tokens of the active Theme.
They colour the severity stripe of banners and notification balloons and the
balloon countdown bar.

Rules: one accent only; never use colour as the sole carrier of meaning
(severity also has an icon and a left stripe); modified/changed markers use
`accent`, not pure blue.

## 3. Typography

| Role | Font | Fallbacks |
|------|------|-----------|
| Heading (section titles, dialog headers) | **IBM Plex Sans** SemiBold | system UI font |
| Body (labels, menus, buttons, tooltips) | **IBM Plex Sans** Regular | system UI font |
| Data (numbers, counts, timestamps, key sequences, versions, captions) | **JetBrains Mono** Regular | system fixed font |

Why this pairing: Plex Sans is open, designed for dense technical UI, with
clear letterforms at 9–10 pt. JetBrains Mono has tabular figures and
distinguishes `0/O`, `1/l/I`, which is exactly what shortcut columns, counters
and small print need. The skill's default pairing uses the mono face for
headings; that was dropped here — mono headings read "terminal" and add noise.

**Numbers, stats and small text always use the Data font** and never go below
the base size (see scale). Fonts are resolved through `QFont::setFamilies`, so
missing families degrade gracefully to the platform fonts.

Scale (points, base = 10): caption 9 (Data font only), body 10, subtitle 11,
title 13, headline 16. Line-height ≈ 1.4. Weights: 400 body, 600 headings.

## 4. Metrics

Metric tokens have one shared default set for every Theme; a Theme may
override any of them (for a denser or rounder look).

### Spacing scale

4 px grid (dense profile): `2 · 4 · 8 · 12 · 16 · 24 · 32`

| Token | px | Typical use |
|-------|----|-------------|
| `space-xs` | 2 | icon/label nudge |
| `space-sm` | 4 | inline gaps, row padding |
| `space-md` | 8 | control padding, group spacing |
| `space-lg` | 12 | dialog section spacing |
| `space-xl` | 16 | dialog margins |
| `space-2xl` | 24 | between major blocks |
| `space-3xl` | 32 | empty states |

### Shape and size

| Token | px | Use |
|-------|----|-----|
| `radius-control` | 4 | buttons, inputs, combo boxes |
| `radius-popup` | 6 | tooltips, popups, balloons |
| `control-height` | 28 | minimum control height (desktop pointer UI; 44 px touch targets do not apply) |
| `focus-width` | 2 | focus outline width |

aIDE's own QSS also uses a few values derived from the tokens; they are not
Design Tokens and are not available to client QSS: `control-content-height`
(`control-height` minus the vertical padding), `check-image` (the check-mark
glyph matching the `accent` lightness) and `data-font` (the Data font family
list).

## 5. Buttons

| Style | Look | When |
|-------|------|------|
| Default | `surface` fill, `border` hairline, `text`; hover `surface-hover`; pressed = `border` fill | most actions |
| Primary (`default` button of a dialog) | `accent` fill, `on-accent` text | exactly one per dialog, the Enter action |
| Flat / tool | transparent, `surface-hover` on hover | toolbars, inline links |
| Disabled | `text-disabled`, no fill change | never hide, always show disabled |
| Destructive | default style + severity-error text; confirm in a dialog | irreversible actions |

All buttons: `control-height` min height, `radius-control` radius, `space-lg`
horizontal padding,
mnemonic (`&`) on every label, tooltip with the shortcut where one exists.

## 6. Keyboard & focus

- Focus is always visible: `focus-width` `accent` outline on inputs/buttons, `accent`
  inset border on list rows. Never remove it.
- Every action is reachable by shortcut and via the key-binding UI; tab order
  follows reading order; `Esc` closes transient UI; `Enter` triggers the
  primary button.
- Selection stays visible when a view loses focus (inactive selection uses the
  same hue at reduced emphasis).

## 7. Motion

Almost none. Colour fades ≤ 150 ms for hover; notifications may fade in/out;
no bouncing, shaking, pulsing, or auto-scrolling. Respect reduced-motion
preferences.

## 8. Anti-patterns to avoid

1. Saturated neon accents or pure `#000` / `#FFF` slabs — glare over long sessions.
2. Red for anything but real errors; no flashing/blinking alerts.
3. Modal dialogs for information that could be a banner or notification.
4. Hiding keyboard focus, or making focus order differ from visual order.
5. Mouse-only features; icon-only buttons without tooltip/accessible name.
6. Proportional fonts for numbers, shortcuts or aligned data (columns jitter).
7. Text below 9 pt, or grey-on-grey below 4.5:1.
8. Colour as the only signal (severity, modified, diff).
9. Decorative gradients, shadows-on-shadows, glassmorphism, animated backgrounds.
10. Mixing styles: one radius, one accent, one icon set (monochrome, theme-tinted).
11. Hard-coded colours or local style sheets in widgets — style through the
    application style sheet, or read Design Tokens (`AppearanceManager::color()`,
    `QPalette`) when painting.
12. Walls of settings without search, grouping or sensible defaults.
13. Surprise: layout shifting on hover/loading; reserve space for async content.
14. Success toasts that need dismissing; confirmations for undoable actions.
