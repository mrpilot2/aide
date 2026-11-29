
#ifndef AIDE_AIDE_CONSTANTS_HPP
#define AIDE_AIDE_CONSTANTS_HPP

#include <aide/hierarchicalid.hpp>
#include <aide/logger/log_helper_macros.hpp>

namespace aide::constants
{
    struct Constants
    {
        // default menus
        const HierarchicalId MAIN_MENU{HierarchicalId("Main Menu")};
        const HierarchicalId MENU_FILE{MAIN_MENU.addLevel("File")};
        const HierarchicalId MENU_VIEW{MAIN_MENU.addLevel("View")};
        const HierarchicalId MENU_WINDOW{MAIN_MENU.addLevel("Window")};
        const HierarchicalId MENU_HELP{MAIN_MENU.addLevel("Help")};

        // actions
        const HierarchicalId FILE_SETTINGS{MENU_FILE.addLevel("Settings")};
        const HierarchicalId FILE_QUIT{MENU_FILE.addLevel("Quit")};

        const HierarchicalId VIEW_FULLSCREEN{MENU_VIEW.addLevel("Full Screen")};

        // Parent of every Tool Window's activate action: the action of Tool
        // Window ID `a/b` is `Main Menu/Window/Tool Windows/a/b`.
        const HierarchicalId WINDOW_TOOL_WINDOWS{
            MENU_WINDOW.addLevel("Tool Windows")};

        const HierarchicalId HELP_CONTENTS{MENU_HELP.addLevel("Help Contents")};
        const HierarchicalId HELP_CONTEXT_HELP{
            MENU_HELP.addLevel("Context Help")};
        const HierarchicalId HELP_SHOW_LOG_IN_FILE_MANAGER{
            MENU_HELP.addLevel("Show Log in File Manager")};
        const HierarchicalId HELP_REPORT_BUG{
            MENU_HELP.addLevel("Report Bug in aIDE")};
        const HierarchicalId HELP_ABOUT_AIDE{MENU_HELP.addLevel("About Aide")};
        const HierarchicalId HELP_ABOUT_QT{MENU_HELP.addLevel("About Qt")};

        // built-in settings pages
        const HierarchicalId SETTINGS_NOTIFICATIONS{
            HierarchicalId("Appearance & Behavior")("Notifications")};
    };

    const static Constants& CONSTANTS()
    {
        try {
            static const Constants ids;
            return ids;
        }
        catch (...) {
            AIDE_LOG_CRITICAL(
                "Could not create hierarchical menu Ids with static "
                "storage duration. This should only happen if the application "
                "is "
                "already out of memory at startup")
            std::terminate();
        }
    }
} // namespace aide::constants

#endif // AIDE_AIDE_CONSTANTS_HPP
