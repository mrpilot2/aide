#ifndef AIDE_SERVICES_PLUGIN_HPP
#define AIDE_SERVICES_PLUGIN_HPP

#include <QObject>

#include <aide/plugininterface.hpp>
#include <aide/registration.hpp>

namespace aide::test
{
    /// Uses the Services of the test application.
    class ServicesPlugin : public PluginInterface
    {
    public:
        PluginStartResult start(PluginContext& context) override;

        void stop() override;

    private:
        // Disconnects from the Service when the plugin is destroyed.
        QObject m_receiver;
        Registration m_reader;
    };
} // namespace aide::test

#endif // AIDE_SERVICES_PLUGIN_HPP
