#ifndef AIDE_FAKE_BANNER_HOST_HPP
#define AIDE_FAKE_BANNER_HOST_HPP

#include <algorithm>
#include <vector>

#include <QString>
#include <QWidget>

#include <aide/bannercontributionsinterface.hpp>
#include <aide/gui/widgets/banner.hpp>

namespace aide::test
{
    /// Shows Banners like the main window does, as children of a widget of
    /// its own.
    class FakeBannerHost : public BannerContributionsInterface
    {
    public:
        widgets::Banner* addBanner(NotificationType type,
                                   const QString& message) override
        {
            auto* banner = new widgets::Banner(type, message, &m_parent);
            QObject::connect(banner, &widgets::Banner::closed, &m_parent,
                             [this, banner] { removeBanner(banner); });
            m_banners.push_back(banner);
            return banner;
        }

        void removeBanner(widgets::Banner* banner) override
        {
            if (std::erase(m_banners, banner) == 0) { return; }
            banner->setParent(nullptr);
            banner->deleteLater();
        }

        [[nodiscard]] const std::vector<widgets::Banner*>& banners() const
        {
            return m_banners;
        }

    private:
        QWidget m_parent;
        std::vector<widgets::Banner*> m_banners;
    };
} // namespace aide::test

#endif // AIDE_FAKE_BANNER_HOST_HPP
