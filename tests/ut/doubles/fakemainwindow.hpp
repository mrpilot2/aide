#ifndef AIDE_FAKE_MAIN_WINDOW_HPP
#define AIDE_FAKE_MAIN_WINDOW_HPP

#include <QByteArray>
#include <QString>

#include <aide/mainwindowinterface.hpp>

namespace aide::test
{
    /// A main window with QMainWindow's central widget, and neither Banners
    /// nor a notification log view.
    class FakeMainWindow : public core::MainWindowInterface
    {
    public:
        void restoreGeometryAndState(QByteArray /*geometry*/,
                                     QByteArray /*state*/) override
        {}

        [[nodiscard]] widgets::NotificationView* notificationLogView()
            const override
        {
            return nullptr;
        }

        widgets::Banner* addBanner(NotificationType /*type*/,
                                   const QString& /*message*/) override
        {
            return nullptr;
        }

        void removeBanner(widgets::Banner* /*banner*/) override {}
    };
} // namespace aide::test

#endif // AIDE_FAKE_MAIN_WINDOW_HPP
