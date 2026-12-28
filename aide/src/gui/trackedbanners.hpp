#ifndef AIDE_TRACKED_BANNERS_HPP
#define AIDE_TRACKED_BANNERS_HPP

#include <vector>

#include <QObject>
#include <QPointer>

#include <aide/gui/widgets/banner.hpp>

#include "plugins/pluginbanners.hpp"

namespace aide::gui
{
    /**
     * @brief Shows Banners through another BannerContributionsInterface, and
     * remembers them to remove them all at once.
     *
     * removeBanner() removes only Banners shown through this object.
     */
    class TrackedBanners : public core::RemovableBanners
    {
    public:
        /// @param host must outlive this object.
        explicit TrackedBanners(BannerContributionsInterface& host);

        void removeAll() override;

        widgets::Banner* addBanner(NotificationType type,
                                   const QString& message) override;

        void removeBanner(widgets::Banner* banner) override;

        [[nodiscard]] bool shows(const widgets::Banner* banner) const override;

    private:
        BannerContributionsInterface& m_host;
        // Ends the connections to the Banners with this object.
        QObject m_connections;
        // Banners the user closed become null.
        std::vector<QPointer<widgets::Banner>> m_banners;
    };
} // namespace aide::gui

#endif // AIDE_TRACKED_BANNERS_HPP
