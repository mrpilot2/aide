#include <catch2/catch_test_macros.hpp>

#include <QJsonObject>
#include <QString>

#include "plugins/buildvalues.hpp"

using aide::core::aideBuildValues;
using aide::core::BuildValueKind;
using aide::core::compareBuildValues;

namespace
{
    QJsonObject valuesOnLinux()
    {
        return {{"aide", "0.4.0"},
                {"aideRevision", "v0.4.0"},
                {"compiler", "Clang 20.1.0"},
                {"qt", "6.9.2"},
                {"spdlog", "1.17.0"},
                {"fmt", "12.1.0"},
                {"abi", "itanium"},
                {"standardLibrary", "libstdc++"},
                {"_GLIBCXX_USE_CXX11_ABI", "1"},
                {"_GLIBCXX_DEBUG", "0"}};
    }
} // namespace

TEST_CASE("Equal build values have no mismatch", "[Plugins]")
{
    REQUIRE(compareBuildValues(valuesOnLinux(), valuesOnLinux()).empty());
}

TEST_CASE("The aIDE revision and the compiler needn't match", "[Plugins]")
{
    auto found            = valuesOnLinux();
    found["aideRevision"] = "v0.4.0-3-gabcdef0";
    found["compiler"]     = "GNU 15.2.0";

    REQUIRE(compareBuildValues(valuesOnLinux(), found).empty());
}

TEST_CASE("Each differing build value is a mismatch, aIDE's version first",
          "[Plugins]")
{
    auto found              = valuesOnLinux();
    found["aide"]           = "0.3.1";
    found["_GLIBCXX_DEBUG"] = "1";

    const auto mismatches = compareBuildValues(valuesOnLinux(), found);

    REQUIRE(mismatches.size() == 2);
    REQUIRE(mismatches.front().kind == BuildValueKind::LibraryVersion);
    REQUIRE(mismatches.front().expected == "0.4.0");
    REQUIRE(mismatches.front().found == "0.3.1");
    REQUIRE(mismatches.back().kind == BuildValueKind::CompilerSetting);
    REQUIRE(mismatches.back().expected == "0");
    REQUIRE(mismatches.back().found == "1");
}

TEST_CASE("A build value that only one side has is a mismatch", "[Plugins]")
{
    auto fewer = valuesOnLinux();
    fewer.remove("fmt");

    const auto missing = compareBuildValues(valuesOnLinux(), fewer);
    REQUIRE(missing.size() == 1);
    REQUIRE(missing.front().expected == "12.1.0");
    REQUIRE(missing.front().found.isEmpty());

    const auto extra = compareBuildValues(fewer, valuesOnLinux());
    REQUIRE(extra.size() == 1);
    REQUIRE(extra.front().expected.isEmpty());
    REQUIRE(extra.front().found == "12.1.0");
}

TEST_CASE("Every build value aIDE records is compared, except those only shown",
          "[Plugins]")
{
    const auto recorded = aideBuildValues();
    for (const auto* key : {"aide", "aideRevision", "compiler", "qt", "spdlog",
                            "fmt", "abi", "standardLibrary"}) {
        INFO(key);
        REQUIRE_FALSE(recorded.value(QLatin1String{key}).toString().isEmpty());
    }
    REQUIRE(recorded.value("qt").toString() == QT_VERSION_STR);

    const auto keys = recorded.keys();
    for (const auto& key : keys) {
        if (key == "aideRevision" || key == "compiler") { continue; }
        INFO(key.toStdString());
        auto changed = recorded;
        changed[key] = "something else";
        REQUIRE(compareBuildValues(recorded, changed).size() == 1);
    }
}
