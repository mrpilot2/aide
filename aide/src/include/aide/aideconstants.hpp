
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

        // The Window menu's Layouts submenu and its commands.
        const HierarchicalId WINDOW_LAYOUTS{MENU_WINDOW.addLevel("Layouts")};
        const HierarchicalId LAYOUTS_DEFAULT{
            WINDOW_LAYOUTS.addLevel("Default")};
        // Parent of each saved layout's apply action: layout `Debugging` is
        // `Main Menu/Window/Layouts/Custom/Debugging`, its Rename and Delete
        // entries are under LAYOUTS_CUSTOM_RENAME and LAYOUTS_CUSTOM_DELETE.
        const HierarchicalId LAYOUTS_CUSTOM{WINDOW_LAYOUTS.addLevel("Custom")};
        const HierarchicalId LAYOUTS_CUSTOM_RENAME{
            LAYOUTS_CUSTOM.addLevel("Rename")};
        const HierarchicalId LAYOUTS_CUSTOM_DELETE{
            LAYOUTS_CUSTOM.addLevel("Delete")};
        const HierarchicalId LAYOUTS_SAVE_AS_NEW{
            WINDOW_LAYOUTS.addLevel("Save Current Layout as New")};

        // Parent of every Tool Window's activate action: the action of Tool
        // Window ID `a/b` is `Main Menu/Window/Tool Windows/a/b`.
        const HierarchicalId WINDOW_TOOL_WINDOWS{
            MENU_WINDOW.addLevel("Tool Windows")};

        // The Window menu's Active Tool Window submenu and its commands.
        const HierarchicalId WINDOW_ACTIVE_TOOL_WINDOW{
            MENU_WINDOW.addLevel("Active Tool Window")};
        const HierarchicalId ACTIVE_TOOL_WINDOW_HIDE{
            WINDOW_ACTIVE_TOOL_WINDOW.addLevel("Hide Active Tool Window")};
        const HierarchicalId ACTIVE_TOOL_WINDOW_HIDE_SIDE{
            WINDOW_ACTIVE_TOOL_WINDOW.addLevel("Hide Side Tool Windows")};
        const HierarchicalId ACTIVE_TOOL_WINDOW_HIDE_BOTTOM{
            WINDOW_ACTIVE_TOOL_WINDOW.addLevel("Hide Bottom Tool Windows")};
        const HierarchicalId ACTIVE_TOOL_WINDOW_HIDE_ALL{
            WINDOW_ACTIVE_TOOL_WINDOW.addLevel("Hide All Windows")};
        const HierarchicalId ACTIVE_TOOL_WINDOW_JUMP_TO_LAST{
            WINDOW_ACTIVE_TOOL_WINDOW.addLevel("Jump to Last Tool Window")};
        const HierarchicalId ACTIVE_TOOL_WINDOW_MAXIMIZE{
            WINDOW_ACTIVE_TOOL_WINDOW.addLevel("Maximize Tool Window")};
        const HierarchicalId ACTIVE_TOOL_WINDOW_VIEW_MODE{
            WINDOW_ACTIVE_TOOL_WINDOW.addLevel("View Mode")};
        const HierarchicalId ACTIVE_TOOL_WINDOW_VIEW_MODE_DOCK_PINNED{
            ACTIVE_TOOL_WINDOW_VIEW_MODE.addLevel("Dock Pinned")};
        const HierarchicalId ACTIVE_TOOL_WINDOW_VIEW_MODE_DOCK_UNPINNED{
            ACTIVE_TOOL_WINDOW_VIEW_MODE.addLevel("Dock Unpinned")};
        const HierarchicalId ACTIVE_TOOL_WINDOW_VIEW_MODE_FLOAT{
            ACTIVE_TOOL_WINDOW_VIEW_MODE.addLevel("Float")};
        const HierarchicalId ACTIVE_TOOL_WINDOW_VIEW_MODE_WINDOW{
            ACTIVE_TOOL_WINDOW_VIEW_MODE.addLevel("Window")};
        const HierarchicalId ACTIVE_TOOL_WINDOW_MOVE_TO{
            WINDOW_ACTIVE_TOOL_WINDOW.addLevel("Move To")};
        const HierarchicalId ACTIVE_TOOL_WINDOW_MOVE_TO_LEFT_TOP{
            ACTIVE_TOOL_WINDOW_MOVE_TO.addLevel("Left Top")};
        const HierarchicalId ACTIVE_TOOL_WINDOW_MOVE_TO_LEFT_BOTTOM{
            ACTIVE_TOOL_WINDOW_MOVE_TO.addLevel("Left Bottom")};
        const HierarchicalId ACTIVE_TOOL_WINDOW_MOVE_TO_RIGHT_TOP{
            ACTIVE_TOOL_WINDOW_MOVE_TO.addLevel("Right Top")};
        const HierarchicalId ACTIVE_TOOL_WINDOW_MOVE_TO_RIGHT_BOTTOM{
            ACTIVE_TOOL_WINDOW_MOVE_TO.addLevel("Right Bottom")};
        const HierarchicalId ACTIVE_TOOL_WINDOW_MOVE_TO_BOTTOM_LEFT{
            ACTIVE_TOOL_WINDOW_MOVE_TO.addLevel("Bottom Left")};
        const HierarchicalId ACTIVE_TOOL_WINDOW_MOVE_TO_BOTTOM_RIGHT{
            ACTIVE_TOOL_WINDOW_MOVE_TO.addLevel("Bottom Right")};
        const HierarchicalId ACTIVE_TOOL_WINDOW_RESIZE{
            WINDOW_ACTIVE_TOOL_WINDOW.addLevel("Resize")};
        const HierarchicalId ACTIVE_TOOL_WINDOW_STRETCH_LEFT{
            ACTIVE_TOOL_WINDOW_RESIZE.addLevel("Stretch to Left")};
        const HierarchicalId ACTIVE_TOOL_WINDOW_STRETCH_RIGHT{
            ACTIVE_TOOL_WINDOW_RESIZE.addLevel("Stretch to Right")};
        const HierarchicalId ACTIVE_TOOL_WINDOW_STRETCH_TOP{
            ACTIVE_TOOL_WINDOW_RESIZE.addLevel("Stretch to Top")};
        const HierarchicalId ACTIVE_TOOL_WINDOW_STRETCH_BOTTOM{
            ACTIVE_TOOL_WINDOW_RESIZE.addLevel("Stretch to Bottom")};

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
        // Applied after every other page: applying it can stop a plugin,
        // which removes the plugin's own page.
        const HierarchicalId SETTINGS_PLUGINS{HierarchicalId("Plugins")};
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
