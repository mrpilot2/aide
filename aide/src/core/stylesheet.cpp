#include "stylesheet.hpp"

#include <QFile>
#include <QHash>
#include <QRegularExpression>
#include <QStringList>

#include <string_view>

#include "designtokens.hpp"

namespace
{
    constexpr float CHECK_GLYPH_LIGHTNESS = 0.5F;
    constexpr auto STYLE_SHEET_RESOURCE   = ":/aide/style/aide.qss";

    QString px(int value)
    {
        return QString::number(value) + "px";
    }

    QString tokenName(std::string_view name)
    {
        return QString::fromUtf8(name.data(),
                                 static_cast<qsizetype>(name.size()));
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
        const aide::design::ColorTokens& colors,
        const aide::design::Metrics& metrics)
    {
        QHash<QString, QString> values;
        for (const auto& token : aide::design::colorTokenFields<QColor>()) {
            values.insert(tokenName(token.first),
                          (colors.*(token.second)).name(QColor::HexRgb));
        }
        for (const auto& token : aide::design::metricTokenFields<int>()) {
            values.insert(tokenName(token.first), px(metrics.*(token.second)));
        }

        // Values derived from tokens, internal to aIDE's QSS.
        // Dark glyph on a light accent (dark theme), white glyph otherwise.
        values.insert("check-image",
                      colors.accent.lightnessF() > CHECK_GLYPH_LIGHTNESS
                          ? ":/aide/style/check-on-dark.svg"
                          : ":/aide/style/check-on-light.svg");
        values.insert("control-content-height",
                      px(metrics.controlHeight - (2 * metrics.spaceSm)));
        values.insert("data-font", dataFamilyList());
        return values;
    }
} // namespace

QString aide::design::resolvePlaceholders(const QString& qss,
                                          const QHash<QString, QString>& values,
                                          QStringList* unknownNames)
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
        if (it != values.cend()) {
            resolved += *it;
        } else {
            resolved += match.captured(0);
            if (unknownNames != nullptr) {
                unknownNames->append(match.captured(1));
            }
        }
        last = match.capturedEnd();
    }
    resolved += qss.mid(last);
    return resolved;
}

aide::design::StyleSheet aide::design::applicationStyleSheet(
    const ColorTokens& colors, const Metrics& metrics,
    const QHash<QString, QColor>& clientColors,
    const QStringList& clientStyleSheets)
{
    StyleSheet sheet;
    auto values = placeholderValues(colors, metrics);
    sheet.text  = resolvePlaceholders(readStyleSheetTemplate(), values,
                                      &sheet.unknownPlaceholders);

    for (auto it = clientColors.cbegin(); it != clientColors.cend(); ++it) {
        values.insert(it.key(), it.value().name(QColor::HexRgb));
    }
    for (const auto& clientSheet : clientStyleSheets) {
        sheet.text += '\n';
        sheet.text += resolvePlaceholders(clientSheet, values,
                                          &sheet.unknownPlaceholders);
    }
    return sheet;
}
