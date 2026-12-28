#include "pluginbanners.hpp"

#include <utility>

#include "contributiongate.hpp"

using aide::core::PluginBanners;
using aide::widgets::Banner;

PluginBanners::PluginBanners(const ContributionGate& gate,
                             std::unique_ptr<RemovableBanners> banners)
    : m_gate{gate}
    , m_banners{std::move(banners)}
{}

void PluginBanners::removeAll()
{
    if (m_banners != nullptr) { m_banners->removeAll(); }
}

Banner* PluginBanners::addBanner(NotificationType type, const QString& message)
{
    if (m_banners == nullptr || !m_gate.canContribute()) { return nullptr; }
    return m_banners->addBanner(type, message);
}

void PluginBanners::removeBanner(Banner* banner)
{
    // Ignores Banners of others, like those the user closed.
    if (m_banners != nullptr && m_gate.canRemove()) {
        m_banners->removeBanner(banner);
    }
}
