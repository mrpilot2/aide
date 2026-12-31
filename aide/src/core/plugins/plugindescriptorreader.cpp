#include "plugindescriptorreader.hpp"

#include <algorithm>
#include <set>
#include <utility>
#include <variant>
#include <vector>

#include <QCoreApplication>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonValue>
#include <QRegularExpression>
#include <QUrl>
#include <QVersionNumber>

using aide::PluginDependency;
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

    // A web URL that paths can be appended to.
    bool isHelpBaseUrl(const QString& text)
    {
        const QUrl url{text, QUrl::StrictMode};
        return isWebUrl(text) && !url.hasQuery() && !url.hasFragment();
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

    // The dependency the entry of "dependencies" declares, or what is wrong
    // with it. Adds the names of its unknown fields to @p unknownFields.
    std::variant<PluginDependency, QString> readDependency(
        const QJsonValue& value, QStringList& unknownFields)
    {
        if (!value.isObject()) { return QStringLiteral("not an object"); }
        auto entry      = value.toObject();
        const auto id   = entry.take(QLatin1String{"id"});
        const auto text = id.toString();
        if (!aide::core::isPluginId(text)) {
            return QStringLiteral("\"id\" is no Plugin ID");
        }

        QVersionNumber minimumVersion;
        if (const auto version = entry.take(QLatin1String{"version"});
            !version.isUndefined()) {
            minimumVersion = parseVersion(version.toString());
            if (minimumVersion.isNull()) {
                return QStringLiteral("\"version\" is not major.minor.patch");
            }
        }

        const auto optional = entry.take(QLatin1String{"optional"});
        if (!optional.isUndefined() && !optional.isBool()) {
            return QStringLiteral("\"optional\" is not true or false");
        }
        unknownFields.append(entry.keys());
        return PluginDependency{.id             = PluginId{text},
                                .minimumVersion = minimumVersion,
                                .optional       = optional.toBool()};
    }

    // The dependencies, or what is wrong with them. Adds the unknown fields
    // of the entries to @p unknownFields, e.g. "dependencies[0].min".
    std::variant<std::vector<PluginDependency>, QString> readDependencies(
        const QJsonValue& value, const QString& ownId,
        QStringList& unknownFields)
    {
        if (!value.isArray()) { return QStringLiteral("not an array"); }
        std::vector<PluginDependency> result;
        std::set<PluginId> ids;
        const auto entries = value.toArray();
        for (qsizetype i = 0; i < entries.size(); ++i) {
            QStringList unknown;
            auto read = readDependency(entries[i], unknown);
            for (const auto& name : unknown) {
                unknownFields.append(
                    QStringLiteral("dependencies[%1].%2").arg(i).arg(name));
            }
            if (const auto* problem = std::get_if<QString>(&read)) {
                return QStringLiteral("entry %1: %2").arg(i).arg(*problem);
            }
            auto& dependency = std::get<PluginDependency>(read);
            if (!ownId.isEmpty() && dependency.id == PluginId{ownId}) {
                return QStringLiteral(
                           "entry %1: a plugin can't depend on "
                           "itself")
                    .arg(i);
            }
            if (!ids.insert(dependency.id).second) {
                return QStringLiteral("entry %1: %2 is listed twice")
                    .arg(i)
                    .arg(dependency.id.value());
            }
            result.push_back(std::move(dependency));
        }
        return result;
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

        // False if the field is missing; a value other than true or false is
        // ignored with a warning.
        bool optionalFlag(const QString& field)
        {
            const auto value = take(field);
            if (value.isUndefined()) { return false; }
            if (value.isBool()) { return value.toBool(); }
            addWarning(field, value);
            return false;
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
                {.reason  = invalidFieldReason(field),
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

        // A malformed value makes the descriptor Invalid.
        std::vector<PluginDependency> dependencies(const QString& ownId)
        {
            const QString field{QStringLiteral("dependencies")};
            const auto value = take(field);
            if (value.isUndefined()) { return {}; }
            auto read = readDependencies(value, ownId, m_unknownFields);
            if (auto* dependencies =
                    std::get_if<std::vector<PluginDependency>>(&read)) {
                return std::move(*dependencies);
            }
            m_errors.push_back(
                {.reason  = invalidFieldReason(field),
                 .logText = QStringLiteral("%1 (%2)").arg(
                     malformed(field, value), std::get<QString>(read))});
            return {};
        }

        [[nodiscard]] const std::vector<InvalidReason>& errors() const
        {
            return m_errors;
        }

        [[nodiscard]] const QStringList& warnings() const { return m_warnings; }

        // The fields that nobody asked for.
        [[nodiscard]] QStringList remaining() const
        {
            return m_fields.keys() + m_unknownFields;
        }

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

        static QString invalidFieldReason(const QString& field)
        {
            return QCoreApplication::translate(
                       "aide::core::PluginDescriptorReader",
                       "Its Plugin Descriptor has no valid \"%1\"")
                .arg(field);
        }

        static QString malformed(const QString& field, const QJsonValue& value)
        {
            return QStringLiteral("\"%1\" is malformed: %2")
                .arg(field, toText(value));
        }

        QJsonObject m_fields;
        std::vector<InvalidReason> m_errors;
        QStringList m_warnings;
        // Those inside fields, which m_fields doesn't hold.
        QStringList m_unknownFields;
    };

    PluginDescriptor::OptionalFields readOptionalFields(FieldReader& reader,
                                                        const QString& id,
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
            .helpBaseUrl = QUrl{reader.optional(QStringLiteral("helpBaseUrl"),
                                                isHelpBaseUrl)},
            .copyright   = reader.optional(QStringLiteral("copyright"), isText),
            .license     = reader.optional(QStringLiteral("license"), isText),
            .dependencies = reader.dependencies(id),
            .requiresRestart =
                reader.optionalFlag(QStringLiteral("requiresRestart"))};
    }
} // namespace

bool aide::core::isPluginId(const QString& text)
{
    return matches(QStringLiteral(R"([a-z0-9_-]+(\.[a-z0-9_-]+)+)"), text);
}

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
        optional      = readOptionalFields(reader, id, locale);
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
