#include "plugindescriptorreader.hpp"

#include <QJsonValue>
#include <QVersionNumber>

using aide::PluginDescriptor;
using aide::PluginId;
using aide::core::PluginDescriptorResult;

namespace
{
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
} // namespace

PluginDescriptorResult aide::core::readPluginDescriptor(
    const QJsonObject& metadata)
{
    const auto fields = metadata.value(QLatin1String{"descriptor"}).toObject();
    const auto id     = fields.value(QLatin1String{"id"}).toString();
    const auto name   = fields.value(QLatin1String{"name"}).toString();
    const auto vendor = fields.value(QLatin1String{"vendor"}).toString();
    const auto version =
        parseVersion(fields.value(QLatin1String{"version"}).toString());

    const auto invalid = [](const char* field) {
        return PluginDescriptorResult{
            .descriptor = {},
            .error      = QStringLiteral("\"%1\" is missing or malformed")
                         .arg(QLatin1String{field})};
    };
    if (id.isEmpty()) { return invalid("id"); }
    if (name.isEmpty()) { return invalid("name"); }
    if (version.isNull()) { return invalid("version"); }
    if (vendor.isEmpty()) { return invalid("vendor"); }

    return {.descriptor = PluginDescriptor{PluginId{id}, name, version, vendor},
            .error      = {}};
}
