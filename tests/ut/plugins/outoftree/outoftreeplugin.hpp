#ifndef AIDE_TEST_OUT_OF_TREE_PLUGIN_HPP
#define AIDE_TEST_OUT_OF_TREE_PLUGIN_HPP

#include <aide/plugininterface.hpp>
#include <aidetest/greetingservice.hpp>

class OutOfTreePlugin : public aide::PluginInterface
{
public:
    aide::PluginStartResult start(aide::PluginContext& context) override;
    void stop() override;

private:
    aidetest::GreetingService* m_service{nullptr};
};

#endif // AIDE_TEST_OUT_OF_TREE_PLUGIN_HPP
