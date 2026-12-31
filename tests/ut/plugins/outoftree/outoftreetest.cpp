// A plugin author's test, without a test framework: starts the plugin with the
// Plugin Test Host against a stand-in for the application's Service.
#include <cstdio>
#include <cstdlib>

#include <QString>
#include <QStringList>

#include <AideTestPluginSdk/pluginsdkinfo.hpp>
#include <aide/application.hpp>
#include <aide/pluginid.hpp>
#include <aide/pluginrecord.hpp>
#include <aide/plugintesthost.hpp>
#include <aide/servicepublisherinterface.hpp>
#include <aidetest/greetingservice.hpp>

namespace
{
    class TestGreeting : public aidetest::GreetingService
    {
    public:
        void greet(const QString& name) override { greeted.append(name); }

        QStringList greeted;
    };

    int fail(const char* what)
    {
        std::fputs(what, stderr);
        std::fputs("\n", stderr);
        return EXIT_FAILURE;
    }
} // namespace

int main()
{
    aide::Application::disableLoggingToConsole();
    TestGreeting greeting;
    aide::PluginTestHost host{aide::pluginsUnderTest(),
                              aidetest::pluginSdkInfo()};
    if (!host.services().publish<aidetest::GreetingService>(greeting)) {
        return fail("The Service wasn't published");
    }
    if (!host.startPlugins().empty()) {
        return fail("A Required Plugin doesn't run");
    }
    if (host.pluginState(aide::PluginId{"test.outoftree"}) !=
        aide::PluginState::Running) {
        return fail("The plugin doesn't run");
    }
    if (greeting.greeted != QStringList{"Hello Out of tree"}) {
        return fail("The plugin didn't greet");
    }
    return EXIT_SUCCESS;
}
