#ifndef AIDE_PLUGIN_CONTEXT_HPP
#define AIDE_PLUGIN_CONTEXT_HPP

#include <string>

#include <aide/actioncontributionsinterface.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/loggerinterface.hpp>
#include <aide/menucontributionsinterface.hpp>
#include <aide/plugindescriptor.hpp>
#include <aide/settingsinterface.hpp>
#include <aide/toolwindowcontributionsinterface.hpp>

class QWidget;

namespace aide
{
    /**
     * @brief What a Plugin is given when it starts: everything it may use and
     * add to.
     *
     * Valid from the call of PluginInterface::start() until
     * PluginInterface::stop() returns, and usable on the GUI thread only;
     * just the loggers work on every thread.
     *
     * After stop() or a failed start(), and before it destroys the Plugin
     * object, aIDE removes what the Plugin added through actions(), menus()
     * and toolWindows(). Shortcuts the user changed and the place of Tool
     * Windows stay stored, for the next time the Plugin runs. Additions at any
     * other time or on another thread are refused and logged as errors; the
     * settings don't check that.
     *
     * The IDs of a Plugin's actions, submenus and Tool Windows must have its
     * Plugin ID as their first level, see makeId(). Others are refused and
     * logged as errors.
     */
    class PluginContext
    {
    public:
        virtual ~PluginContext() = default;

        /// The Plugin's own descriptor.
        [[nodiscard]] virtual const PluginDescriptor& descriptor() const = 0;

        /**
         * @brief An ID for something the Plugin adds: its Plugin ID followed
         * by @p level. Add further levels to the result as needed.
         * @param level is not copied, like every level of a HierarchicalId;
         * use a string literal.
         */
        [[nodiscard]] virtual HierarchicalId makeId(
            const char* level) const = 0;

        /// The logger named after the Plugin ID. It can be used on every
        /// thread and stays usable after the Plugin was stopped.
        [[nodiscard]] virtual LoggerPtr logger() const = 0;

        /**
         * @brief A logger for a part of the Plugin, named
         * `<Plugin ID>.<name>`; the same one for the same @p name. Can be
         * called and used on every thread.
         */
        [[nodiscard]] virtual LoggerPtr logger(
            const std::string& name) const = 0;

        /**
         * @brief The Plugin's own part of the application's versionable
         * settings, for the user's preferences.
         *
         * Every key is below `Plugins/<Plugin ID>`, which isn't part of the
         * keys used here. The values stay stored when the Plugin stops.
         */
        [[nodiscard]] virtual SettingsInterface& versionableSettings() = 0;

        /// The same in the unversionable settings, for what is only of use on
        /// this computer.
        [[nodiscard]] virtual SettingsInterface& unversionableSettings() = 0;

        /// The parent for the Plugin's dialogs.
        [[nodiscard]] virtual QWidget* dialogParent() const = 0;

        /// Adds actions. The Plugin keeps owning them.
        [[nodiscard]] virtual ActionContributionsInterface& actions() = 0;

        /// Adds to the application's menus and to the Plugin's own submenus.
        [[nodiscard]] virtual MenuContributionsInterface& menus() = 0;

        /**
         * @brief Adds Tool Windows, and shows and hides the Plugin's own ones.
         *
         * Those of others can only be queried.
         */
        [[nodiscard]] virtual ToolWindowContributionsInterface&
        toolWindows() = 0;
    };
} // namespace aide

#endif // AIDE_PLUGIN_CONTEXT_HPP
