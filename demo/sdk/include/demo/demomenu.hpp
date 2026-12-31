#ifndef DEMO_DEMO_MENU_HPP
#define DEMO_DEMO_MENU_HPP

#include <aide/aideconstants.hpp>
#include <aide/hierarchicalid.hpp>

namespace demo
{
    /// The ID of the demo's "Demo" menu in the menu bar, to which Plugins
    /// add their entries with PluginContext::menus().
    [[nodiscard]] inline aide::HierarchicalId demoMenuId()
    {
        return aide::constants::CONSTANTS().MAIN_MENU.addLevel("Demo");
    }
} // namespace demo

#endif // DEMO_DEMO_MENU_HPP
