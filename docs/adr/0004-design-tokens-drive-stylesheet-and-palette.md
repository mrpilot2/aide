# Design Tokens drive both the application stylesheet and the palette

A Theme is defined by its Color Scheme and a set of Design Tokens (colours and metrics), not by a `QPalette`. From the active Theme's tokens `AppearanceManager` generates **both** the application-wide Qt style sheet and the application `QPalette`; neither is derived from the other. Tokens are the single source of truth so that styling can express what a palette cannot (radii, padding, control heights, colours with no palette role such as `control-border` or the severity colours), and so client applications can restyle aIDE through their own QSS that references the same tokens via `${token-name}` placeholders.

The palette is still generated — deliberately — because QSS does not reach widgets that paint themselves from `palette()` (aIDE's placeholder text, Banner, NotificationBalloon, GotItTooltip, item delegates, and any third-party widget). Dropping it would leave those widgets on platform colours.

**Considered Options**

- *Palette as source, stylesheet derived from palette roles* (the previous design): forced tokens to borrow unrelated roles (`Midlight` for hover, `Dark` for border, `Mid` for control border) and gave clients no way to add colours or metrics.
- *Stylesheet only, no palette*: breaks every custom-painted widget, ours and clients'.
- *Tokens as source, QSS + palette as outputs*: chosen.

**Consequences**

- Breaking change to the public `aide::Theme` (no `QPalette` member); released as a major version.
- A Theme declares its Color Scheme instead of having it inferred from palette luminance; the scheme decides fallback values for tokens a Theme does not set, including Client Tokens.
- The System Theme uses the Light tokens when the OS reports no light/dark preference, rather than raw platform colours.
- Fonts are not tokens; they remain a user setting.
