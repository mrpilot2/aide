#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <QJsonArray>
#include <QJsonObject>
#include <QLocale>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QVersionNumber>

#include "plugins/plugindescriptorreader.hpp"

using aide::PluginId;
using aide::core::PluginDescriptorResult;
using aide::core::readPluginDescriptor;

namespace
{
    QJsonObject validFields()
    {
        return {{"id", "com.acme.myplugin"},
                {"name", "My Plugin"},
                {"version", "2.10.3"},
                {"vendor", "Acme"}};
    }

    PluginDescriptorResult read(const QJsonObject& fields,
                                const QLocale& locale = QLocale::c())
    {
        return readPluginDescriptor({{"format", 1}, {"descriptor", fields}},
                                    locale);
    }

    // Valid fields plus one more.
    QJsonObject validFieldsAnd(const QString& field, const QJsonValue& value)
    {
        auto fields   = validFields();
        fields[field] = value;
        return fields;
    }
} // namespace

TEST_CASE("The Plugin Descriptor is read from the embedded metadata",
          "[Plugins]")
{
    const auto result = read(validFields());

    REQUIRE(result.errors.empty());
    REQUIRE(result.warnings.isEmpty());
    REQUIRE(result.unknownFields.isEmpty());
    const auto& descriptor = result.descriptor;
    REQUIRE(descriptor.id() == PluginId{"com.acme.myplugin"});
    REQUIRE(descriptor.name() == "My Plugin");
    REQUIRE(descriptor.version() == QVersionNumber(2, 10, 3));
    REQUIRE(descriptor.vendor() == "Acme");
    REQUIRE(descriptor.description().isEmpty());
    REQUIRE(descriptor.group().isEmpty());
    REQUIRE(descriptor.projectUrl().isEmpty());
    REQUIRE(descriptor.docsUrl().isEmpty());
    REQUIRE(descriptor.copyright().isEmpty());
    REQUIRE(descriptor.license().isEmpty());
}

TEST_CASE("The optional fields of a Plugin Descriptor are read", "[Plugins]")
{
    auto fields           = validFields();
    fields["description"] = "Imports drawings";
    fields["group"]       = "Import";
    fields["projectUrl"]  = "https://acme.example/myplugin";
    fields["docsUrl"]     = "http://docs.acme.example/?plugin=my#start";
    fields["copyright"]   = "2026 Acme";
    fields["license"]     = "MIT";

    const auto result = read(fields);

    REQUIRE(result.errors.empty());
    REQUIRE(result.warnings.isEmpty());
    REQUIRE(result.unknownFields.isEmpty());
    const auto& descriptor = result.descriptor;
    REQUIRE(descriptor.description() == "Imports drawings");
    REQUIRE(descriptor.group() == "Import");
    REQUIRE(descriptor.projectUrl() == QUrl{"https://acme.example/myplugin"});
    REQUIRE(descriptor.docsUrl() ==
            QUrl{"http://docs.acme.example/?plugin=my#start"});
    REQUIRE(descriptor.copyright() == "2026 Acme");
    REQUIRE(descriptor.license() == "MIT");
}

TEST_CASE("A Plugin Descriptor without a required field is invalid",
          "[Plugins]")
{
    const QString field = GENERATE("id", "name", "version", "vendor");
    auto fields         = validFields();

    SECTION("when it is missing")
    {
        fields.remove(field);
    }
    SECTION("when it is not a text")
    {
        fields[field] = true;
    }
    SECTION("when it is blank")
    {
        fields[field] = " ";
    }

    const auto result = read(fields);

    REQUIRE(result.errors.size() == 1);
    REQUIRE(result.errors.front().reason.contains(field));
    REQUIRE(result.errors.front().logText.contains(field));
}

TEST_CASE("What is usable of an invalid Plugin Descriptor is kept", "[Plugins]")
{
    auto fields = validFields();
    fields.remove("vendor");
    fields["version"] = "1.0";

    const auto result = read(fields);

    REQUIRE(result.errors.size() == 2);
    REQUIRE(result.descriptor.id() == PluginId{"com.acme.myplugin"});
    REQUIRE(result.descriptor.name() == "My Plugin");
    REQUIRE(result.descriptor.version().isNull());
}

TEST_CASE("A Plugin version other than major.minor.patch is invalid",
          "[Plugins]")
{
    const QString version =
        GENERATE("1", "1.2", "1.2.3.4", "1.2.3-beta", "v1.2.3");

    const auto result = read(validFieldsAnd("version", version));

    REQUIRE(result.errors.size() == 1);
    REQUIRE(result.errors.front().logText.contains(version));
}

TEST_CASE("A malformed Plugin ID is invalid", "[Plugins]")
{
    const QString id = GENERATE("myplugin", "com.Acme.plugin", "com..plugin",
                                ".com.acme", "com.acme.", "com.acme/plugin",
                                "com.acme plugin", "com.äcme", "com.acme\n");

    REQUIRE(read(validFieldsAnd("id", id)).errors.size() == 1);
}

TEST_CASE("A Plugin ID may have digits, - and _", "[Plugins]")
{
    REQUIRE(read(validFieldsAnd("id", "3d.my_plug-in")).errors.empty());
}

TEST_CASE("Plugin IDs of aIDE itself are reserved", "[Plugins]")
{
    const auto result = read(validFieldsAnd("id", "aide.something"));

    REQUIRE(result.errors.size() == 1);
    REQUIRE(result.errors.front().reason.contains("reserved"));
    REQUIRE(read(validFieldsAnd("id", "aidetools.x")).errors.empty());
}

TEST_CASE("A malformed optional field is ignored with a warning", "[Plugins]")
{
    const QString field = GENERATE("description", "group", "projectUrl",
                                   "docsUrl", "copyright", "license");
    const QJsonValue value =
        GENERATE(QJsonValue{true}, QJsonValue{""}, QJsonValue{QJsonArray{}});

    const auto result = read(validFieldsAnd(field, value));

    REQUIRE(result.errors.empty());
    REQUIRE(result.warnings.size() == 1);
    REQUIRE(result.warnings.front().contains(field));
}

TEST_CASE("Only http and https URLs are accepted", "[Plugins]")
{
    const QString field = GENERATE("projectUrl", "docsUrl");
    const QString url =
        GENERATE("file:///etc/passwd", "ftp://acme.example", "acme.example",
                 "javascript:alert(1)", "https://", "https://acme .example");

    const auto result = read(validFieldsAnd(field, url));

    REQUIRE(result.errors.empty());
    REQUIRE(result.warnings.size() == 1);
    REQUIRE(result.descriptor.projectUrl().isEmpty());
    REQUIRE(result.descriptor.docsUrl().isEmpty());
}

TEST_CASE("An unknown field of a Plugin Descriptor is ignored", "[Plugins]")
{
    const QString field = GENERATE("icon", "Name", "vendor[de]");

    const auto result = read(validFieldsAnd(field, "x"));

    REQUIRE(result.errors.empty());
    REQUIRE(result.warnings.isEmpty());
    REQUIRE(result.unknownFields == QStringList{field});
}

TEST_CASE("The name is in the application's language", "[Plugins]")
{
    auto fields           = validFields();
    fields["name[de]"]    = "Mein Plugin";
    fields["name[pt_BR]"] = "Meu plugin";
    fields["name[zh-CN]"] = "我的插件";
    fields["name[sv_se]"] = "Min plugin";
    const auto [locale, name] =
        GENERATE(table<QString, QString>({{"de_DE", "Mein Plugin"},
                                          {"de_AT", "Mein Plugin"},
                                          {"pt_BR", "Meu plugin"},
                                          {"zh_CN", "我的插件"},
                                          {"sv_SE", "Min plugin"},
                                          {"fr_FR", "My Plugin"},
                                          {"en_US", "My Plugin"},
                                          {"C", "My Plugin"}}));

    const auto result = read(fields, QLocale{locale});

    REQUIRE(result.descriptor.name() == name);
    REQUIRE(result.warnings.isEmpty());
    REQUIRE(result.unknownFields.isEmpty());
}

TEST_CASE("The description is in the application's language", "[Plugins]")
{
    auto fields               = validFields();
    fields["description"]     = "Imports drawings";
    fields["description[de]"] = "Importiert Zeichnungen";

    REQUIRE(read(fields, QLocale{"de_DE"}).descriptor.description() ==
            "Importiert Zeichnungen");
    REQUIRE(read(fields, QLocale{"fr_FR"}).descriptor.description() ==
            "Imports drawings");
}

TEST_CASE("A malformed translation is ignored with a warning", "[Plugins]")
{
    const auto [field, value] = GENERATE(
        table<QString, QJsonValue>({{"name[de]", 1},
                                    {"name[de]", ""},
                                    {"name[]", "Mein Plugin"},
                                    {"name[German]", "Mein Plugin"},
                                    {"description[d", "Mein Plugin"}}));

    const auto result = read(validFieldsAnd(field, value), QLocale{"de_DE"});

    REQUIRE(result.errors.empty());
    REQUIRE(result.warnings.size() == 1);
    REQUIRE(result.warnings.front().contains(field));
    REQUIRE(result.descriptor.name() == "My Plugin");
}

TEST_CASE("Of a newer descriptor format only the lasting fields are read",
          "[Plugins]")
{
    auto fields           = validFields();
    fields["name[de]"]    = QJsonObject{};
    fields["description"] = QJsonObject{};
    fields["future"]      = true;

    const auto result = readPluginDescriptor(
        {{"format", 2}, {"descriptor", fields}}, QLocale::c());

    REQUIRE(result.format == 2);
    REQUIRE(result.errors.empty());
    REQUIRE(result.warnings.isEmpty());
    REQUIRE(result.unknownFields.isEmpty());
    REQUIRE(result.descriptor.id() == PluginId{"com.acme.myplugin"});
    REQUIRE(result.descriptor.name() == "My Plugin");
    REQUIRE(result.descriptor.version() == QVersionNumber(2, 10, 3));
    REQUIRE(result.descriptor.vendor() == "Acme");
}

TEST_CASE("A newer descriptor format may have other rules", "[Plugins]")
{
    auto fields       = validFields();
    fields["version"] = "2.0.0-beta";

    const auto result = readPluginDescriptor(
        {{"format", 2}, {"descriptor", fields}}, QLocale::c());

    REQUIRE(result.errors.empty());
    REQUIRE(result.descriptor.version().isNull());
    REQUIRE(result.descriptor.name() == "My Plugin");
}

TEST_CASE("Metadata without a descriptor format is invalid", "[Plugins]")
{
    const QJsonValue format =
        GENERATE(QJsonValue{QJsonValue::Undefined}, QJsonValue{0},
                 QJsonValue{true}, QJsonValue{"1"});

    const auto result = readPluginDescriptor(
        {{"format", format}, {"descriptor", validFields()}}, QLocale::c());

    REQUIRE(result.errors.size() == 1);
    REQUIRE(result.errors.front().reason.contains("format"));
}

TEST_CASE("Metadata without a Plugin Descriptor is invalid", "[Plugins]")
{
    REQUIRE_FALSE(readPluginDescriptor({}).errors.empty());
}
