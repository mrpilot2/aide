#include "translatedplugin.hpp"

#include <QCoreApplication>

#include "pluginevents.hpp"

using aide::PluginStartResult;
using aide::test::TranslatedPlugin;

namespace
{
    QByteArray greeting()
    {
        return QCoreApplication::translate("aide::test::TranslatedPlugin",
                                           "Hello")
            .toUtf8();
    }
} // namespace

PluginStartResult TranslatedPlugin::start(
    [[maybe_unused]] PluginContext& context)
{
    aide::test::recordPluginEvent("start " + greeting());
    return PluginStartResult::success();
}

void TranslatedPlugin::stop()
{
    aide::test::recordPluginEvent("stop " + greeting());
}
