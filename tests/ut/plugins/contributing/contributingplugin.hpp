#ifndef AIDE_CONTRIBUTING_PLUGIN_HPP
#define AIDE_CONTRIBUTING_PLUGIN_HPP

#include <QAction>

#include <aide/plugininterface.hpp>

namespace aide::test
{
    /// Uses everything the Plugin Context offers.
    class ContributingPlugin : public PluginInterface
    {
    public:
        ContributingPlugin() = default;
        ~ContributingPlugin() override;

        ContributingPlugin(const ContributingPlugin&)            = delete;
        ContributingPlugin& operator=(const ContributingPlugin&) = delete;
        ContributingPlugin(ContributingPlugin&&)                 = delete;
        ContributingPlugin& operator=(ContributingPlugin&&)      = delete;

        PluginStartResult start(PluginContext& context) override;

        void stop() override;

    private:
        QAction m_open{"Open"};
    };
} // namespace aide::test

#endif // AIDE_CONTRIBUTING_PLUGIN_HPP
