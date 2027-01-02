#ifndef AIDE_COMMON_SETTINGS_KEYS_HPP
#define AIDE_COMMON_SETTINGS_KEYS_HPP

#include <aide/hierarchicalid.hpp>
#include <aide/logger/log_helper_macros.hpp>

namespace aide::core::settings
{
    struct Keys
    {
        struct System
        {
            const HierarchicalId ASK_EXIT_CONFIRMATION =
                HierarchicalId("System")("Behavior")("AskExitConfirmation");
        };

        struct Ui
        {
            const HierarchicalId MAIN_WINDOW_GEOMETRY_KEY{
                HierarchicalId("Geometry")("MainWindow")};
            const HierarchicalId MAIN_WINDOW_STATE_KEY{
                HierarchicalId("State")("MainWindow")};
            const HierarchicalId TOOL_WINDOWS_STATE_KEY{
                HierarchicalId("State")("ToolWindows")};
            const HierarchicalId TOOL_WINDOW_LAYOUTS_KEY{
                HierarchicalId("State")("ToolWindowLayouts")};
            const HierarchicalId SETTINGS_DIALOG_GEOMETRY_KEY{
                HierarchicalId("Geometry")("SettingsDialog")};
            const HierarchicalId SETTINGS_DIALOG_SPLITTER_GEOMETRY_KEY{
                HierarchicalId("Geometry")("SettingsDialog")("Splitter")};
            const HierarchicalId SETTINGS_DIALOG_SPLITTER_STATE_KEY{
                HierarchicalId("State")("SettingsDialog")("Splitter")};
            const HierarchicalId SETTINGS_DIALOG_TREE_VIEW_GEOMETRY_KEY{
                HierarchicalId("Geometry")("SettingsDialog")("TreeView")};
            const HierarchicalId SETTINGS_DIALOG_TREE_VIEW_SELECTED_ITEM_KEY{
                HierarchicalId("State")("SettingsDialog")("TreeView")(
                    "SelectedItem")};
            const HierarchicalId SETTINGS_DIALOG_SEARCH_HISTORY_KEY{
                HierarchicalId("State")("SettingsDialog")("SearchHistory")};
            const HierarchicalId PLUGINS_PAGE_SPLITTER_STATE_KEY{HierarchicalId(
                "State")("SettingsDialog")("PluginsPage")("Splitter")};
        };

        struct Plugins
        {
            // The Plugin IDs of the last notification about incompatible
            // plugins.
            const HierarchicalId NOTIFIED_INCOMPATIBLE_PLUGINS{
                HierarchicalId("State")("Plugins")("NotifiedIncompatible")};
        };

        const Ui UI{};
        const System SYSTEM{};
        const Plugins PLUGINS{};
    };

    const static Keys& KEYS()
    {
        try {
            static const Keys keys;
            return keys;
        }
        catch (...) {
            AIDE_LOG_CRITICAL(
                "CommonSettingsKeys: could not create settings keys with "
                "static storage duration. This should only happen if the "
                "application is already out of memory at startup")
            std::terminate();
        }
    }
} // namespace aide::core::settings

#endif // AIDE_COMMON_SETTINGS_KEYS_HPP
