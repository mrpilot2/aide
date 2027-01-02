#ifndef AIDE_PLUGIN_CONTEXT_HPP
#define AIDE_PLUGIN_CONTEXT_HPP

#include <string>

#include <aide/actioncontributionsinterface.hpp>
#include <aide/appearancecontributionsinterface.hpp>
#include <aide/bannercontributionsinterface.hpp>
#include <aide/closecheckregistryinterface.hpp>
#include <aide/helptopicid.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/loggerinterface.hpp>
#include <aide/menucontributionsinterface.hpp>
#include <aide/notificationcontributionsinterface.hpp>
#include <aide/plugindescriptor.hpp>
#include <aide/servicesinterface.hpp>
#include <aide/settingsinterface.hpp>
#include <aide/settingspagecontributionsinterface.hpp>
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
     * object, aIDE removes what the Plugin added through the interfaces
     * below. The user's choices, such as changed shortcuts, the place of Tool
     * Windows, the settings of Notification Groups and the saved Theme, stay
     * stored, for the next time the Plugin runs. Additions at any other time
     * or on another thread are refused and logged as errors; the settings
     * don't check that.
     *
     * The IDs of a Plugin's actions, submenus, Tool Windows and Notification
     * Groups must have its Plugin ID as their first level, see makeId().
     * Others are refused and logged as errors, like changes to what others
     * added. A settings page group, Theme name or token name in use stays with
     * its first registration: the Plugin's call returns false and logs an
     * error.
     *
     * Switching the active Theme or font, changing shortcuts of existing
     * actions, Do Not Disturb, clearing the notification log and Tool Window
     * Layouts are left to the client and the user, and so is the central
     * widget, unless the client names the Plugin that sets it, see
     * setCentralWidget().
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

        /**
         * @brief Adds pages to the Settings dialog, and removes the
         * Plugin's own ones.
         *
         * Their groups needn't start with the Plugin ID. The application's
         * Plugins page is applied last, so a Plugin's page is saved before
         * it disappears.
         */
        [[nodiscard]] virtual SettingsPageContributionsInterface&
        settingsPages() = 0;

        /**
         * @brief Registers Notification Groups and posts notifications to
         * them.
         *
         * The Plugin posts to and removes notifications of the groups it
         * registered only. When the Plugin is stopped, its notifications stay
         * in the log, without their buttons, and their balloons are closed.
         * The user's choices for its groups stay stored.
         */
        [[nodiscard]] virtual NotificationContributionsInterface&
        notifications() = 0;

        /// Shows Banners above the main window's central widget, and closes
        /// the Plugin's own ones. Those still shown when the Plugin is
        /// stopped are closed.
        [[nodiscard]] virtual BannerContributionsInterface& banners() = 0;

        /**
         * @brief Adds Themes, Client Tokens and style sheets, and removes the
         * Plugin's own ones.
         *
         * What the Plugin adds in start() is applied once, when start()
         * returns; a Theme that is the user's saved choice becomes active
         * then. Until then, color(), metric() and colorScheme() return the
         * values from before start(), so a token defined in start() can't be
         * read there yet. When the Plugin is stopped, its Themes, tokens and
         * style sheets are removed and the appearance is applied once; if its
         * Theme was active, the System Theme takes its place until the Plugin
         * runs again.
         */
        [[nodiscard]] virtual AppearanceContributionsInterface&
        appearance() = 0;

        /**
         * @brief Registers Close Checks, and unregisters the Plugin's own
         * ones.
         *
         * They run before the client's, those of a Plugin that started later
         * first, and those of one Plugin in registration order. One that
         * throws is logged as an error naming the Plugin and counts as
         * CloseCheckAnswer::GoOn. They are removed when the Plugin is
         * stopped.
         */
        [[nodiscard]] virtual CloseCheckRegistryInterface& closeChecks() = 0;

        /**
         * @brief Finds the client's Services and those of other Plugins, and
         * publishes the Plugin's own, during its start() only.
         *
         * The IDs of the Plugin's Services must start with its Plugin ID.
         * What it finds in start() stays valid until its stop() returns.
         * Its Services are withdrawn after its stop() or a failed start().
         */
        [[nodiscard]] virtual ServicesInterface& services() = 0;

        /**
         * @brief Declares the Help Topic @p id, which the Plugin's widgets,
         * settings pages or Tool Windows use, so that
         * Application::declaredHelpTopics() lists it.
         *
         * @p id must be `<Plugin ID>/<rest>`; others are refused and logged
         * as errors. With a "helpBaseUrl" in its plugin.json, the Plugin's
         * topics open on `<helpBaseUrl>/<rest>/`, otherwise on the client's
         * help site at `<client Help Base URL>/<Plugin ID>/<rest>/`, in both
         * cases after the client's remaps, and not at all if the client
         * disabled them. The declarations are removed when the Plugin is
         * stopped.
         * @return whether @p id was declared.
         */
        virtual bool declareHelpTopic(const HelpTopicId& id) = 0;

        /**
         * @brief Makes @p widget the main window's central widget, below the
         * Banners, if the client named this Plugin with
         * ApplicationConfig::setCentralWidgetPlugin(); other Plugins are
         * refused and logged as errors.
         *
         * aIDE takes ownership of @p widget and keeps the client's central
         * widget hidden meanwhile. A later call deletes the Plugin's previous
         * widget right away; null deletes it and shows the client's again, as
         * aIDE does when the Plugin is stopped. A client that sets a central
         * widget meanwhile replaces the Plugin's.
         * @return whether @p widget is the central widget; if not, the Plugin
         * keeps owning it.
         */
        virtual bool setCentralWidget(QWidget* widget) = 0;
    };
} // namespace aide

#endif // AIDE_PLUGIN_CONTEXT_HPP
