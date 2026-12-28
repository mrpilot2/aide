#ifndef AIDE_PLUGIN_BANNERS_HPP
#define AIDE_PLUGIN_BANNERS_HPP

#include <functional>
#include <memory>

#include <aide/bannercontributionsinterface.hpp>

namespace aide::core
{
    class ContributionGate;

    /// Banners shown through it, which it can remove all at once.
    class RemovableBanners : public BannerContributionsInterface
    {
    public:
        /// Removes the Banners shown through this object that are still
        /// shown.
        virtual void removeAll() = 0;

        /// Whether @p banner was shown through this object and still is.
        [[nodiscard]] virtual bool shows(
            const widgets::Banner* banner) const = 0;
    };

    using RemovableBannersFactory =
        std::function<std::unique_ptr<RemovableBanners>()>;

    /// Passes a Plugin's Banners on, and removes them again.
    class PluginBanners : public BannerContributionsInterface
    {
    public:
        /// @param gate must outlive this object.
        /// @param banners null if the application shows no Banners.
        PluginBanners(const ContributionGate& gate,
                      std::unique_ptr<RemovableBanners> banners);

        /// Removes the Plugin's Banners. Close the gate before.
        void removeAll();

        widgets::Banner* addBanner(NotificationType type,
                                   const QString& message) override;

        void removeBanner(widgets::Banner* banner) override;

    private:
        const ContributionGate& m_gate;
        std::unique_ptr<RemovableBanners> m_banners;
    };
} // namespace aide::core

#endif // AIDE_PLUGIN_BANNERS_HPP
