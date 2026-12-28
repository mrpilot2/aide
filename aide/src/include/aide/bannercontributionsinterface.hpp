#ifndef AIDE_BANNER_CONTRIBUTIONS_INTERFACE_HPP
#define AIDE_BANNER_CONTRIBUTIONS_INTERFACE_HPP

#include <aide/notificationtype.hpp>

class QString;

namespace aide::widgets
{
    class Banner;
} // namespace aide::widgets

namespace aide
{
    /**
     * @brief Shows Banners above the main window's central widget: the part
     * of the core::MainWindowInterface that is open to Plugins too.
     */
    class BannerContributionsInterface
    {
    public:
        virtual ~BannerContributionsInterface() = default;

        /**
         * @brief Pushes a Banner above the central widget. Several Banners
         * stack vertically, the newest at the bottom.
         *
         * The Banner closes when the user clicks its close button.
         * @return the Banner, to add actions to; nullptr when it is refused.
         */
        virtual widgets::Banner* addBanner(NotificationType type,
                                           const QString& message) = 0;

        /// Removes and deletes a Banner that addBanner() returned. Does
        /// nothing if it is not shown.
        virtual void removeBanner(widgets::Banner* banner) = 0;
    };
} // namespace aide

#endif // AIDE_BANNER_CONTRIBUTIONS_INTERFACE_HPP
