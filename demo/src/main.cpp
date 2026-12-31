#include <memory>

#include <QDir>
#include <QString>

#include <aide/application.hpp>
#include <aide/applicationconfig.hpp>
#include <aide/gui/translatorinterface.hpp>

#include "colorschemereactor.hpp"
#include "demosetup.hpp"
#include "demoworkspace.hpp"

int main(int argc, char* argv[])
{
    aide::Application::setOrganizationName("aide_company");
    aide::Application::setApplicationName("Fancy_Aide_Demo");
    aide::Application::setApplicationDisplayName("Fancy Aide Demo");

    // Declared before the Application and so destroyed after it: it holds
    // the demo's Services, which the Plugins use until they stop.
    std::unique_ptr<demo::DemoParts> demoParts;

    // See demo::demoConfig() for the features, URL launcher and help the
    // demo configures.
    aide::Application app(argc, argv, demo::demoConfig());

    app.translator()->addAdditionalTranslationFilePath(
        QDir(":/demo_translations"), QString("demo"));

    demoParts = demo::setUpDemo(app);
    demo::startPlugins(app);

    return aide::Application::exec();
}
