#ifndef AIDE_DESIGNTOKENS_HPP
#define AIDE_DESIGNTOKENS_HPP

#include <QColor>
#include <QFont>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QPalette>
#include <QStringList>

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

    /// Colour tokens of one scheme. Order and names match the design doc.
    struct Colors
    {
        QRgb window;
        QRgb base;
        QRgb altBase;
        QRgb surface;
        QRgb surfaceHover;
        QRgb border;
        QRgb controlBorder;
        QRgb text;
        QRgb textMuted;
        QRgb textDisabled;
        QRgb accent;
        QRgb selection;
        QRgb onSelection;
        QRgb tooltip;
        QRgb onAccent;
    };

    constexpr Colors DARK{.window        = 0x1B1F27,
                          .base          = 0x14171D,
                          .altBase       = 0x1F242D,
                          .surface       = 0x232833,
                          .surfaceHover  = 0x2C3442,
                          .border        = 0x343B49,
                          .controlBorder = 0x5B6577,
                          .text          = 0xE6E9EF,
                          .textMuted     = 0xA3ADBD,
                          .textDisabled  = 0x6F7A8C,
                          .accent        = 0x7FB0E8,
                          .selection     = 0x3A6EA5,
                          .onSelection   = 0xF4F7FB,
                          .tooltip       = 0x2C3442,
                          .onAccent      = 0x0F1420};

    constexpr Colors LIGHT{.window        = 0xF3F4F7,
                           .base          = 0xFFFFFF,
                           .altBase       = 0xF6F7FA,
                           .surface       = 0xE9ECF1,
                           .surfaceHover  = 0xDDE2EA,
                           .border        = 0xCBD1DB,
                           .controlBorder = 0x8791A1,
                           .text          = 0x1F2430,
                           .textMuted     = 0x566073,
                           .textDisabled  = 0x7B8494,
                           .accent        = 0x2A62A6,
                           .selection     = 0x2A62A6,
                           .onSelection   = 0xFFFFFF,
                           .tooltip       = 0xFFFBE6,
                           .onAccent      = 0xFFFFFF};

    /// Builds the application palette for one scheme.
    inline QPalette paletteFor(const Colors& tokens)
    {
        QPalette pal;
        const auto set = [&pal](QPalette::ColorRole role, QRgb rgb) {
            pal.setColor(role, QColor(rgb));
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
            pal.setColor(QPalette::Disabled, role, QColor(tokens.textDisabled));
        }
        pal.setColor(QPalette::Disabled, QPalette::Highlight,
                     QColor(tokens.border));
        return pal;
    }

    /**
     * @brief Colour tokens read back from a palette-defined Theme.
     *
     * Transitional adapter for Themes that still carry a QPalette (client
     * Themes, System when the OS reports no colour scheme): it inverts the
     * role mapping of paletteFor() so the style sheet can be resolved from
     * tokens for them, too.
     */
    inline Colors colorsFromPalette(const QPalette& pal)
    {
        const auto rgb = [&pal](QPalette::ColorRole role) {
            return pal.color(role).rgb();
        };
        return Colors{
            .window        = rgb(QPalette::Window),
            .base          = rgb(QPalette::Base),
            .altBase       = rgb(QPalette::AlternateBase),
            .surface       = rgb(QPalette::Button),
            .surfaceHover  = rgb(QPalette::Midlight),
            .border        = rgb(QPalette::Dark),
            .controlBorder = rgb(QPalette::Mid),
            .text          = rgb(QPalette::Text),
            .textMuted     = rgb(QPalette::PlaceholderText),
            .textDisabled = pal.color(QPalette::Disabled, QPalette::Text).rgb(),
            .accent       = rgb(QPalette::Link),
            .selection    = rgb(QPalette::Highlight),
            .onSelection  = rgb(QPalette::HighlightedText),
            .tooltip      = rgb(QPalette::ToolTipBase),
            .onAccent     = rgb(QPalette::HighlightedText)};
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
