#include <QObject>

#include <aide/pluginfactoryinterface.hpp>

#include "pluginevents.hpp"

// A plugin library that wasn't built with aide_add_plugin(), which would refuse
// its descriptor: it has no version.
class InvalidPluginFactory
    : public QObject
    , public aide::PluginFactoryInterface
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "aide.PluginFactoryInterface" FILE "metadata.json")
    Q_INTERFACES(aide::PluginFactoryInterface)

public:
    [[nodiscard]] aide::PluginPtr create() const override
    {
        aide::test::recordPluginEvent("create Invalid");
        return nullptr;
    }
};

#include "invalidplugin.moc"
