#ifndef AIDE_DESIGNTOKENS_HPP
#define AIDE_DESIGNTOKENS_HPP

#include <array>
#include <cstddef>
#include <optional>
#include <utility>

#include <QColor>
#include <QFont>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QPalette>
#include <QStringList>

#include <aide/colorscheme.hpp>
#include <aide/themetokens.hpp>
#include <string_view>

/**
 * @file designtokens.hpp
 * @brief Implementation of the aIDE design system (see docs/design-system.md).
 *
 * Colours are 0xRRGGBB values; fonts are family lists that degrade to the
 * platform fonts when the preferred faces are not installed.
 */
namespace aide::design
{
    // --- Spacing scale (px, 4 px grid) -------------------------------------
    constexpr int SPACE_XS  = 2;
    constexpr int SPACE_SM  = 4;
    constexpr int SPACE_MD  = 8;
    constexpr int SPACE_LG  = 12;
    constexpr int SPACE_XL  = 16;
    constexpr int SPACE_2XL = 24;
    constexpr int SPACE_3XL = 32;

    constexpr int RADIUS_CONTROL = 4;
    constexpr int RADIUS_POPUP   = 6;
    constexpr int CONTROL_HEIGHT = 28;
    constexpr int FOCUS_WIDTH    = 2;

    // --- Typography ----------------------------------------------------------
    constexpr auto BODY_FONT_FAMILY = "IBM Plex Sans";
    constexpr auto DATA_FONT_FAMILY = "JetBrains Mono";
    constexpr int HEADING_WEIGHT    = QFont::DemiBold;

    /// Metric token values in pixels.
    using Metrics = MetricTokenSet<int>;

    /// The shared default metric set, used by every Theme that does not
    /// override a metric.
    constexpr Metrics DEFAULT_METRICS{.spaceXs       = SPACE_XS,
                                      .spaceSm       = SPACE_SM,
                                      .spaceMd       = SPACE_MD,
                                      .spaceLg       = SPACE_LG,
                                      .spaceXl       = SPACE_XL,
                                      .space2xl      = SPACE_2XL,
                                      .space3xl      = SPACE_3XL,
                                      .radiusControl = RADIUS_CONTROL,
                                      .radiusPopup   = RADIUS_POPUP,
                                      .controlHeight = CONTROL_HEIGHT,
                                      .focusWidth    = FOCUS_WIDTH};

    /// Kebab-case name and field of every metric token, in the order of
    /// MetricTokenSet (see colorTokenFields()).
    template <typename T>
    constexpr auto metricTokenFields()
    {
        using Set = MetricTokenSet<T>;
        return std::to_array<std::pair<std::string_view, T Set::*>>({
            {"space-xs", &Set::spaceXs},
            {"space-sm", &Set::spaceSm},
            {"space-md", &Set::spaceMd},
            {"space-lg", &Set::spaceLg},
            {"space-xl", &Set::spaceXl},
            {"space-2xl", &Set::space2xl},
            {"space-3xl", &Set::space3xl},
            {"radius-control", &Set::radiusControl},
            {"radius-popup", &Set::radiusPopup},
            {"control-height", &Set::controlHeight},
            {"focus-width", &Set::focusWidth},
        });
    }

    /// Effective metric tokens of a Theme: its \p overrides on top of the
    /// shared defaults.
    inline Metrics resolveMetrics(const ThemeMetrics& overrides)
    {
        constexpr auto overrideFields = metricTokenFields<std::optional<int>>();
        constexpr auto tokenFields    = metricTokenFields<int>();

        Metrics metrics = DEFAULT_METRICS;
        for (std::size_t i = 0; i < tokenFields.size(); ++i) {
            const auto& themeValue = overrides.*(overrideFields.at(i).second);
            if (themeValue) {
                metrics.*(tokenFields.at(i).second) = *themeValue;
            }
        }
        return metrics;
    }

    /// Built-in colour token values of one Color Scheme (0xRRGGBB).
    using Colors = ColorTokenSet<QRgb>;

    /// Effective colour tokens of the active Theme.
    using ColorTokens = ColorTokenSet<QColor>;

    /**
     * @brief Kebab-case name and field of every colour token, in the order
     * of ColorTokenSet.
     *
     * One table for every value type, so the built-in sets, a Theme's
     * overrides and the effective tokens are always walked in step.
     */
    template <typename T>
    constexpr auto colorTokenFields()
    {
        using Set = ColorTokenSet<T>;
        return std::to_array<std::pair<std::string_view, T Set::*>>({
            {"window", &Set::window},
            {"base", &Set::base},
            {"alt-base", &Set::altBase},
            {"surface", &Set::surface},
            {"surface-hover", &Set::surfaceHover},
            {"border", &Set::border},
            {"control-border", &Set::controlBorder},
            {"text", &Set::text},
            {"text-muted", &Set::textMuted},
            {"text-disabled", &Set::textDisabled},
            {"accent", &Set::accent},
            {"selection", &Set::selection},
            {"on-selection", &Set::onSelection},
            {"tooltip", &Set::tooltip},
            {"on-accent", &Set::onAccent},
            {"severity-info", &Set::severityInfo},
            {"severity-success", &Set::severitySuccess},
            {"severity-warning", &Set::severityWarning},
            {"severity-error", &Set::severityError},
        });
    }

    constexpr Colors DARK{.window          = 0x1B1F27,
                          .base            = 0x14171D,
                          .altBase         = 0x1F242D,
                          .surface         = 0x232833,
                          .surfaceHover    = 0x2C3442,
                          .border          = 0x343B49,
                          .controlBorder   = 0x5B6577,
                          .text            = 0xE6E9EF,
                          .textMuted       = 0xA3ADBD,
                          .textDisabled    = 0x6F7A8C,
                          .accent          = 0x7FB0E8,
                          .selection       = 0x3A6EA5,
                          .onSelection     = 0xF4F7FB,
                          .tooltip         = 0x2C3442,
                          .onAccent        = 0x0F1420,
                          .severityInfo    = 0x548AF7,
                          .severitySuccess = 0x5FAD65,
                          .severityWarning = 0xCBA64D,
                          .severityError   = 0xE0707A};

    constexpr Colors LIGHT{.window          = 0xF3F4F7,
                           .base            = 0xFFFFFF,
                           .altBase         = 0xF6F7FA,
                           .surface         = 0xE9ECF1,
                           .surfaceHover    = 0xDDE2EA,
                           .border          = 0xCBD1DB,
                           .controlBorder   = 0x8791A1,
                           .text            = 0x1F2430,
                           .textMuted       = 0x566073,
                           .textDisabled    = 0x7B8494,
                           .accent          = 0x2A62A6,
                           .selection       = 0x2A62A6,
                           .onSelection     = 0xFFFFFF,
                           .tooltip         = 0xFFFBE6,
                           .onAccent        = 0xFFFFFF,
                           .severityInfo    = 0x3574F0,
                           .severitySuccess = 0x369650,
                           .severityWarning = 0xB88400,
                           .severityError   = 0xDB5860};

    /**
     * @brief Effective colour tokens of a Theme: its \p overrides on top of
     * the built-in set for \p scheme.
     */
    inline ColorTokens resolveColors(ColorScheme scheme,
                                     const ThemeColors& overrides)
    {
        const Colors& defaults = (scheme == ColorScheme::Dark) ? DARK : LIGHT;
        constexpr auto defaultFields = colorTokenFields<QRgb>();
        constexpr auto overrideFields =
            colorTokenFields<std::optional<QColor>>();
        constexpr auto tokenFields = colorTokenFields<QColor>();

        ColorTokens tokens;
        for (std::size_t i = 0; i < tokenFields.size(); ++i) {
            const auto& themeValue = overrides.*(overrideFields.at(i).second);
            tokens.*(tokenFields.at(i).second) = themeValue.value_or(
                QColor(defaults.*(defaultFields.at(i).second)));
        }
        return tokens;
    }

    /// Builds the application palette from the effective colour tokens.
    inline QPalette paletteFor(const ColorTokens& tokens)
    {
        QPalette pal;
        const auto set = [&pal](QPalette::ColorRole role, const QColor& color) {
            pal.setColor(role, color);
        };
        set(QPalette::Window, tokens.window);
        set(QPalette::WindowText, tokens.text);
        set(QPalette::Base, tokens.base);
        set(QPalette::AlternateBase, tokens.altBase);
        set(QPalette::ToolTipBase, tokens.tooltip);
        set(QPalette::ToolTipText, tokens.text);
        set(QPalette::Text, tokens.text);
        set(QPalette::Button, tokens.surface);
        set(QPalette::ButtonText, tokens.text);
        set(QPalette::BrightText, tokens.text);
        set(QPalette::PlaceholderText, tokens.textMuted);
        set(QPalette::Link, tokens.accent);
        set(QPalette::LinkVisited, tokens.accent);
        set(QPalette::Highlight, tokens.selection);
        set(QPalette::HighlightedText, tokens.onSelection);
        set(QPalette::Light, tokens.surfaceHover);
        set(QPalette::Midlight, tokens.surfaceHover);
        set(QPalette::Mid, tokens.controlBorder);
        set(QPalette::Dark, tokens.border);
        set(QPalette::Shadow, tokens.border);
        for (auto role : {QPalette::WindowText, QPalette::Text,
                          QPalette::ButtonText, QPalette::PlaceholderText}) {
            pal.setColor(QPalette::Disabled, role, tokens.textDisabled);
        }
        pal.setColor(QPalette::Disabled, QPalette::Highlight, tokens.border);
        return pal;
    }

    /// Colour marking "modified / user-changed" entries (accent, never pure
    /// blue, so it stays readable on dark surfaces).
    inline QColor modifiedMarkerColor()
    {
        return QGuiApplication::palette().color(QPalette::Link);
    }

    /// Font for numbers, key sequences, timestamps and other small data text.
    inline QFont dataFont(const QFont& base)
    {
        QFont font = base;
        QStringList families{DATA_FONT_FAMILY};
        families
            << QFontDatabase::systemFont(QFontDatabase::FixedFont).family();
        font.setFamilies(families);
        font.setStyleHint(QFont::Monospace);
        return font;
    }

    /// Preferred UI font family if installed, otherwise \p fallback.
    inline QString preferredBodyFamily(const QString& fallback)
    {
        return QFontDatabase::families().contains(QString(BODY_FONT_FAMILY))
                   ? QString(BODY_FONT_FAMILY)
                   : fallback;
    }
} // namespace aide::design

#endif // AIDE_DESIGNTOKENS_HPP
