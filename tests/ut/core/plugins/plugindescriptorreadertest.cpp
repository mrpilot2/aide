#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <QJsonObject>
#include <QString>
#include <QVersionNumber>

#include "plugins/plugindescriptorreader.hpp"

using aide::PluginDescriptor;
using aide::PluginId;
using aide::core::readPluginDescriptor;

namespace
{
    QJsonObject validFields()
    {
        return {{"id", "com.acme.cadtools"},
                {"name", "CAD Tools"},
                {"version", "2.10.3"},
                {"vendor", "Acme"}};
    }
} // namespace

TEST_CASE("The Plugin Descriptor is read from the embedded metadata",
          "[Plugins]")
{
    const auto result = readPluginDescriptor({{"descriptor", validFields()}});

    const auto descriptor =
        result.descriptor.value_or(PluginDescriptor{{}, {}, {}, {}});
    REQUIRE(descriptor.id() == PluginId{"com.acme.cadtools"});
    REQUIRE(descriptor.name() == "CAD Tools");
    REQUIRE(descriptor.version() == QVersionNumber(2, 10, 3));
    REQUIRE(descriptor.vendor() == "Acme");
}

TEST_CASE("A Plugin Descriptor without a required field is refused",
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

    const auto result = readPluginDescriptor({{"descriptor", fields}});

    REQUIRE_FALSE(result.descriptor.has_value());
    REQUIRE(result.error.contains(field));
}

TEST_CASE("A Plugin version other than major.minor.patch is refused",
          "[Plugins]")
{
    const QString version =
        GENERATE("1", "1.2", "1.2.3.4", "1.2.3-beta", "v1.2.3");
    auto fields       = validFields();
    fields["version"] = version;

    const auto result = readPluginDescriptor({{"descriptor", fields}});

    REQUIRE_FALSE(result.descriptor.has_value());
    REQUIRE(result.error.contains("version"));
}

TEST_CASE("Metadata without a Plugin Descriptor is refused", "[Plugins]")
{
    REQUIRE_FALSE(readPluginDescriptor({}).descriptor.has_value());
}
