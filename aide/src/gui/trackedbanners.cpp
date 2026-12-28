#include "trackedbanners.hpp"

#include <algorithm>
#include <utility>

using aide::gui::TrackedBanners;
using aide::widgets::Banner;

TrackedBanners::TrackedBanners(BannerContributionsInterface& host)
    : m_host{host}
{}

void TrackedBanners::removeAll()
{
    const auto banners = std::exchange(m_banners, {});
    for (const auto& banner : banners) {
        if (!banner.isNull()) { m_host.removeBanner(banner); }
    }
}

Banner* TrackedBanners::addBanner(NotificationType type, const QString& message)
{
    auto* banner = m_host.addBanner(type, message);
    if (banner == nullptr) { return nullptr; }
    std::erase_if(m_banners, [](const auto& shown) { return shown.isNull(); });
    m_banners.emplace_back(banner);
    // The user may close it; it is deleted only later.
    QObject::connect(banner, &Banner::closed, &m_connections,
                     [this, banner] { std::erase(m_banners, banner); });
    return banner;
}

bool TrackedBanners::shows(const Banner* banner) const
{
    return banner != nullptr &&
           std::ranges::find(m_banners, banner) != m_banners.end();
}

void TrackedBanners::removeBanner(Banner* banner)
{
    if (banner == nullptr || std::erase(m_banners, banner) == 0) { return; }
    m_host.removeBanner(banner);
}
