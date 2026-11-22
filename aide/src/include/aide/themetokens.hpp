#ifndef AIDE_THEME_TOKENS_HPP
#define AIDE_THEME_TOKENS_HPP

#include <optional>

#include <QColor>

namespace aide
{
    /**
     * @brief aIDE's colour Design Tokens, one field per token.
     *
     * The field order and names follow docs/design-system.md; in style
     * sheets and in AppearanceManager::color() each token is addressed by its
     * kebab-case name (`altBase` is `alt-base`, `severityError` is
     * `severity-error`, …).
     *
     * @tparam T The value type: `std::optional<QColor>` for the overrides a
     *           Theme declares (see ThemeColors).
     */
    template <typename T>
    struct ColorTokenSet
    {
        T window{};
        T base{};
        T altBase{};
        T surface{};
        T surfaceHover{};
        T border{};
        T controlBorder{};
        T text{};
        T textMuted{};
        T textDisabled{};
        T accent{};
        T selection{};
        T onSelection{};
        T tooltip{};
        T onAccent{};
        T severityInfo{};
        T severitySuccess{};
        T severityWarning{};
        T severityError{};
    };

    /**
     * @brief The colour tokens a Theme overrides.
     *
     * Every token left unset falls back to aIDE's built-in value for the
     * Theme's declared Color Scheme, so a Theme only names what differs:
     * `ThemeColors{.accent = QColor("#ff8800")}`.
     */
    using ThemeColors = ColorTokenSet<std::optional<QColor>>;
} // namespace aide

#endif // AIDE_THEME_TOKENS_HPP
