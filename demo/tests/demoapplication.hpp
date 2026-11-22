#ifndef DEMO_TESTS_DEMOAPPLICATION_HPP
#define DEMO_TESTS_DEMOAPPLICATION_HPP

#include <array>
#include <memory>

#include <aide/application.hpp>

#include "colorschemereactor.hpp"
#include "demosetup.hpp"
#include "mockurllauncher.hpp"

namespace demo::test
{
    struct ApplicationNames
    {
        ApplicationNames()
        {
            aide::Application::disableLoggingToConsole();
            aide::Application::setOrganizationName("aide_company");
            aide::Application::setApplicationName("aide_test");
        }
    };

    // The demo application exactly as main() builds it, except that URLs
    // go to a mock launcher instead of the system browser.
    struct DemoApplication : ApplicationNames
    {
        std::shared_ptr<aide::test::MockUrlLauncher> browser{
            std::make_shared<aide::test::MockUrlLauncher>()};
        int numberOfArgs{1};
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast)
        std::array<char*, 1> appName{{const_cast<char*>("aide_demo")}};
        aide::Application app{numberOfArgs, appName.data(),
                              demo::demoConfig(browser)};
        std::unique_ptr<demo::ColorSchemeReactor> reactor{demo::setUpDemo(app)};
    };
} // namespace demo::test

#endif // DEMO_TESTS_DEMOAPPLICATION_HPP
