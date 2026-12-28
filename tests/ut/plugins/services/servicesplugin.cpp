#include "servicesplugin.hpp"

#include <QObject>
#include <QString>

#include <aide/plugincontext.hpp>
#include <aide/servicesinterface.hpp>
#include <aidetest/greetingservice.hpp>
#include <aidetest/newsservice.hpp>

#include "pluginevents.hpp"

using aide::PluginStartResult;
using aide::test::ServicesPlugin;
using aidetest::GreetingService;
using aidetest::NewsService;

PluginStartResult ServicesPlugin::start(PluginContext& context)
{
    auto* greeting = context.services().find<GreetingService>();
    auto* news     = context.services().find<NewsService>();
    if (greeting == nullptr || news == nullptr) {
        return PluginStartResult::failure("The application has no news");
    }

    greeting->greet(context.descriptor().name());
    m_reader = news->addReader(context.descriptor().name());
    QObject::connect(news, &NewsService::published, &m_receiver,
                     [](const QString& headline) {
                         recordPluginEvent("read " + headline.toUtf8());
                     });
    return PluginStartResult::success();
}

void ServicesPlugin::stop() {}
