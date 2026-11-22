#include "stylesheet.hpp"

#include <QFile>
#include <QHash>
#include <QRegularExpression>
#include <QStringList>

#include "designtokens.hpp"

namespace
{
    constexpr float CHECK_GLYPH_LIGHTNESS = 0.5F;
    constexpr auto STYLE_SHEET_RESOURCE   = ":/aide/style/aide.qss";

    QString css(QRgb rgb)
    {
        return QColor(rgb).name(QColor::HexRgb);
    }

    QString px(int value)
    {
        return QString::number(value) + "px";
    }

    // Quoted, comma-separated CSS font-family list for the data font.
    QString dataFamilyList()
    {
        const auto families = aide::design::dataFont(QFont{}).families();
        QStringList quoted;
        for (const auto& family : families) {
            quoted << QString("\"%1\"").arg(family);
        }
        return quoted.join(", ");
    }

    QString readStyleSheetTemplate()
    {
        QFile qssFile(STYLE_SHEET_RESOURCE);
        if (!qssFile.open(QIODevice::ReadOnly | QIODevice::Text)) { return {}; }
        return QString::fromUtf8(qssFile.readAll());
    }

    // Placeholder name → resolved value. Keyed by the full kebab-case name, so
    // names sharing a prefix (text / text-muted) cannot collide.
    QHash<QString, QString> placeholderValues(
        const aide::design::Colors& colors)
    {
        // Dark glyph on a light accent (dark theme), white glyph otherwise.
        const QString checkImage =
            QColor(colors.accent).lightnessF() > CHECK_GLYPH_LIGHTNESS
                ? ":/aide/style/check-on-dark.svg"
                : ":/aide/style/check-on-light.svg";

        return {
            // Colour tokens
            {"window", css(colors.window)},
            {"base", css(colors.base)},
            {"alt-base", css(colors.altBase)},
            {"surface", css(colors.surface)},
            {"surface-hover", css(colors.surfaceHover)},
            {"border", css(colors.border)},
            {"control-border", css(colors.controlBorder)},
            {"text", css(colors.text)},
            {"text-muted", css(colors.textMuted)},
            {"text-disabled", css(colors.textDisabled)},
            {"accent", css(colors.accent)},
            {"selection", css(colors.selection)},
            {"on-selection", css(colors.onSelection)},
            {"tooltip", css(colors.tooltip)},
            {"on-accent", css(colors.onAccent)},
            // Metric tokens
            {"space-xs", px(aide::design::SPACE_XS)},
            {"space-sm", px(aide::design::SPACE_SM)},
            {"space-md", px(aide::design::SPACE_MD)},
            {"space-lg", px(aide::design::SPACE_LG)},
            {"space-xl", px(aide::design::SPACE_XL)},
            {"space-2xl", px(aide::design::SPACE_2XL)},
            {"space-3xl", px(aide::design::SPACE_3XL)},
            {"radius-control", px(aide::design::RADIUS_CONTROL)},
            {"radius-popup", px(aide::design::RADIUS_POPUP)},
            {"control-height", px(aide::design::CONTROL_HEIGHT)},
            {"focus-width", px(aide::design::FOCUS_WIDTH)},
            // Values derived from tokens, internal to aIDE's QSS
            {"control-content-height",
             px(aide::design::CONTROL_HEIGHT - (2 * aide::design::SPACE_SM))},
            {"check-image", checkImage},
            {"data-font", dataFamilyList()},
        };
    }
} // namespace

QString aide::design::resolvePlaceholders(const QString& qss,
                                          const QHash<QString, QString>& values)
{
    static const QRegularExpression placeholder(R"(\$\{([A-Za-z0-9_-]+)\})");

    QString resolved;
    resolved.reserve(qss.size());
    qsizetype last = 0;
    auto matches   = placeholder.globalMatch(qss);
    while (matches.hasNext()) {
        const auto match = matches.next();
        resolved += qss.mid(last, match.capturedStart() - last);
        const auto it = values.constFind(match.captured(1));
        resolved += (it != values.cend()) ? *it : match.captured(0);
        last = match.capturedEnd();
    }
    resolved += qss.mid(last);
    return resolved;
}

QString aide::design::applicationStyleSheet(const Colors& colors)
{
    return resolvePlaceholders(readStyleSheetTemplate(),
                               placeholderValues(colors));
}
