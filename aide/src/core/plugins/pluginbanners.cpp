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
    if (m_banners == nullptr || !m_gate.canRemove()) { return; }
    if (!m_banners->shows(banner)) {
        m_gate.refuse("it can remove only its own Banners");
        return;
    }
    m_banners->removeBanner(banner);
}
