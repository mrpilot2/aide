#include "plugindescriptorreader.hpp"

#include <algorithm>
#include <utility>

#include <QCoreApplication>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonValue>
#include <QRegularExpression>
#include <QUrl>
#include <QVersionNumber>

using aide::PluginDescriptor;
using aide::PluginId;
using aide::core::InvalidReason;
using aide::core::PluginDescriptorResult;

namespace
{
    bool matches(const QString& pattern, const QString& text)
    {
        return QRegularExpression{QRegularExpression::anchoredPattern(pattern)}
            .match(text)
            .hasMatch();
    }

    bool isText(const QString& text)
    {
        return !text.trimmed().isEmpty();
    }

    bool isPluginId(const QString& text)
    {
        return matches(QStringLiteral(R"([a-z0-9_-]+(\.[a-z0-9_-]+)+)"), text);
    }

    // The version if it is exactly major.minor.patch, otherwise a null one.
    QVersionNumber parseVersion(const QString& text)
    {
        constexpr int segments{3};
        qsizetype suffixIndex{0};
        const auto version = QVersionNumber::fromString(text, &suffixIndex);
        return suffixIndex == text.size() && version.segmentCount() == segments
                   ? version
                   : QVersionNumber{};
    }

    bool isVersion(const QString& text)
    {
        return !parseVersion(text).isNull();
    }

    bool isWebUrl(const QString& text)
    {
        const QUrl url{text, QUrl::StrictMode};
        return url.isValid() && !url.host().isEmpty() &&
               (url.scheme() == QLatin1String{"http"} ||
                url.scheme() == QLatin1String{"https"});
    }

    // The JSON text of the value.
    QString toText(const QJsonValue& value)
    {
        const auto array =
            QJsonDocument{QJsonArray{value}}.toJson(QJsonDocument::Compact);
        return QString::fromUtf8(array.sliced(1, array.size() - 2));
    }

    // The language tag in lower case with "_" as separator, e.g. "de_at".
    QString normalized(const QString& tag)
    {
        return tag.toLower().replace(QLatin1Char{'-'}, QLatin1Char{'_'});
    }

    // The part of a language tag before the first "_", e.g. "de" of "de_at".
    QString languageOf(const QString& tag)
    {
        return tag.section(QLatin1Char{'_'}, 0, 0);
    }

    // Reads the fields of a descriptor and collects what is wrong with them.
    class FieldReader
    {
    public:
        explicit FieldReader(QJsonObject fields)
            : m_fields{std::move(fields)}
        {}

        // The text, or an empty one if it is missing or malformed.
        QString required(const QString& field, bool (*isValid)(const QString&))
        {
            const auto value = take(field);
            auto text        = value.toString();
            if (isValid(text)) { return text; }
            addError(field, value);
            return {};
        }

        QString optional(const QString& field, bool (*isValid)(const QString&))
        {
            const auto value = take(field);
            if (value.isUndefined()) { return {}; }
            auto text = value.toString();
            if (isValid(text)) { return text; }
            addWarning(field, value);
            return {};
        }

        // The best translation of the field, given as "<field>[<language>]",
        // or @p untranslated.
        QString translated(const QString& field, const QString& untranslated,
                           const QLocale& locale)
        {
            const auto texts = takeTranslations(field);

            auto tags = locale.uiLanguages();
            std::ranges::transform(tags, tags.begin(), normalized);
            for (qsizetype i = 0; i < tags.size(); ++i) {
                if (texts.contains(tags[i])) { return texts[tags[i]]; }

                // The bare language after all its variants.
                const auto language = languageOf(tags[i]);
                if (i + 1 < tags.size() &&
                    languageOf(tags[i + 1]) == language) {
                    continue;
                }
                if (texts.contains(language)) { return texts[language]; }
                // The untranslated text is English, so a user who prefers
                // English doesn't get the next language.
                if (language == QLatin1String{"en"}) { break; }
            }
            return untranslated;
        }

        void addError(const QString& field, const QJsonValue& value)
        {
            m_errors.push_back(
                {.reason = QCoreApplication::translate(
                               "aide::core::PluginDescriptorReader",
                               "Its Plugin Descriptor has no valid \"%1\"")
                               .arg(field),
                 .logText = value.isUndefined()
                                ? QStringLiteral("\"%1\" is missing").arg(field)
                                : malformed(field, value)});
        }

        void addReservedId(const QString& id)
        {
            m_errors.push_back(
                {.reason = QCoreApplication::translate(
                     "aide::core::PluginDescriptorReader",
                     "Plugin IDs that start with \"aide.\" are reserved"),
                 .logText =
                     QStringLiteral("the prefix \"aide.\" of the Plugin ID %1 "
                                    "is reserved")
                         .arg(id)});
        }

        [[nodiscard]] const std::vector<InvalidReason>& errors() const
        {
            return m_errors;
        }

        [[nodiscard]] const QStringList& warnings() const { return m_warnings; }

        // The fields that nobody asked for.
        [[nodiscard]] QStringList remaining() const { return m_fields.keys(); }

    private:
        QJsonValue take(const QString& field) { return m_fields.take(field); }

        // The valid translations by normalized language tag.
        QHash<QString, QString> takeTranslations(const QString& field)
        {
            const QString prefix = field + QLatin1Char{'['};
            QHash<QString, QString> result;
            const auto names = m_fields.keys();
            for (const auto& name : names) {
                if (!name.startsWith(prefix)) { continue; }
                const auto value = take(name);
                const auto text  = value.toString();
                const auto tag   = name.sliced(prefix.size()).chopped(1);
                if (!isText(text) || !name.endsWith(QLatin1Char{']'}) ||
                    !matches(
                        QStringLiteral("[a-z][a-z][a-z]?([_-][A-Za-z0-9]+)*"),
                        tag)) {
                    addWarning(name, value);
                    continue;
                }
                result.insert(normalized(tag), text);
            }
            return result;
        }

        void addWarning(const QString& field, const QJsonValue& value)
        {
            m_warnings.append(malformed(field, value));
        }

        static QString malformed(const QString& field, const QJsonValue& value)
        {
            return QStringLiteral("\"%1\" is malformed: %2")
                .arg(field, toText(value));
        }

        QJsonObject m_fields;
        std::vector<InvalidReason> m_errors;
        QStringList m_warnings;
    };

    PluginDescriptor::OptionalFields readOptionalFields(FieldReader& reader,
                                                        const QLocale& locale)
    {
        const auto description =
            reader.optional(QStringLiteral("description"), isText);
        return {
            .description = reader.translated(QStringLiteral("description"),
                                             description, locale),
            .group       = reader.optional(QStringLiteral("group"), isText),
            .projectUrl =
                QUrl{reader.optional(QStringLiteral("projectUrl"), isWebUrl)},
            .docsUrl =
                QUrl{reader.optional(QStringLiteral("docsUrl"), isWebUrl)},
            .copyright = reader.optional(QStringLiteral("copyright"), isText),
            .license   = reader.optional(QStringLiteral("license"), isText)};
    }
} // namespace

PluginDescriptorResult aide::core::readPluginDescriptor(
    const QJsonObject& metadata, const QLocale& locale)
{
    FieldReader reader{metadata.value(QLatin1String{"descriptor"}).toObject()};

    const auto formatValue = metadata.value(QLatin1String{"format"});
    // 0 if it is missing or no whole number.
    const auto format = std::max(formatValue.toInt(), 0);
    if (format == 0) { reader.addError(QStringLiteral("format"), formatValue); }

    auto id = reader.required(QStringLiteral("id"), isPluginId);
    if (id.startsWith(QLatin1String{"aide."})) {
        reader.addReservedId(id);
        id.clear();
    }
    auto name = reader.required(QStringLiteral("name"), isText);
    const auto version =
        parseVersion(reader.required(QStringLiteral("version"), isVersion));
    const auto vendor = reader.required(QStringLiteral("vendor"), isText);

    PluginDescriptor::OptionalFields optional;
    std::vector<InvalidReason> errors;
    QStringList unknownFields;
    if (format <= PLUGIN_DESCRIPTOR_FORMAT) {
        name          = reader.translated(QStringLiteral("name"), name, locale);
        optional      = readOptionalFields(reader, locale);
        errors        = reader.errors();
        unknownFields = reader.remaining();
    }

    return {.descriptor =
                PluginDescriptor{PluginId{id}, name, version, vendor, optional},
            .format        = format,
            .errors        = errors,
            .warnings      = reader.warnings(),
            .unknownFields = unknownFields};
}
