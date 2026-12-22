#ifndef AIDE_MAIN_WINDOW_INTERFACE_HPP
#define AIDE_MAIN_WINDOW_INTERFACE_HPP

#include <memory>

#include <QMainWindow>

#include <aide/aidecore_export.h>
#include <aide/notificationtype.hpp>

class QString;
class QWidget;

namespace aide::widgets
{
    class Banner;
    class NotificationView;
} // namespace aide::widgets

namespace aide::core
{
    class AIDECORE_EXPORT MainWindowInterface : public QMainWindow
    {
    public:
        explicit MainWindowInterface(QWidget* parent = nullptr);

        ~MainWindowInterface() override;

        MainWindowInterface(const MainWindowInterface&)            = delete;
        MainWindowInterface& operator=(const MainWindowInterface&) = delete;
        MainWindowInterface(MainWindowInterface&&)                 = delete;
        MainWindowInterface& operator=(MainWindowInterface&&)      = delete;

        /**
         * @brief Sets the client's central widget, taking ownership of it.
         *
         * Behaves like QMainWindow::setCentralWidget(), which it hides: a
         * previous central widget is deleted, and Banners (addBanner()) sit
         * above it. With ApplicationConfig::Feature::ToolWindows on, the
         * widget goes into the central area of the docking layout instead of
         * QMainWindow's own central slot. Call it through this interface (as
         * Application::mainWindow() returns it), not through a QMainWindow
         * pointer, which would replace the docking layout.
         */
        void setCentralWidget(QWidget* widget);

        /**
         * @brief The widget set with setCentralWidget(), or the Banner host
         * wrapping it once a Banner was added; hides
         * QMainWindow::centralWidget() like setCentralWidget() does.
         */
        [[nodiscard]] QWidget* centralWidget() const;

        /**
         * @brief Removes the central widget without deleting it and passes
         * ownership to the caller; hides QMainWindow::takeCentralWidget()
         * like setCentralWidget() does.
         */
        QWidget* takeCentralWidget();

        virtual void restoreGeometryAndState(QByteArray geometry,
                                             QByteArray state) = 0;

        virtual aide::widgets::Banner* addBanner(NotificationType type,
                                                 const QString& message) = 0;

        virtual void removeBanner(aide::widgets::Banner* banner) = 0;

        /**
         * @brief The aIDE-owned notification log view (#155), already wired
         * so its "Notification Settings..." overflow entries open the
         * Settings dialog on the built-in Notifications page. Not added to
         * any layout by aIDE itself -- the consumer embeds it wherever they
         * want (e.g. a side panel).
         */
        [[nodiscard]] virtual aide::widgets::NotificationView*
        notificationLogView() const = 0;

    protected:
        /// Implements setCentralWidget(); defaults to QMainWindow's.
        virtual void setCentralContent(QWidget* widget);

        /// Implements centralWidget(); defaults to QMainWindow's.
        [[nodiscard]] virtual QWidget* centralContent() const;

        /// Implements takeCentralWidget(); defaults to QMainWindow's.
        virtual QWidget* takeCentralContent();
    };

    using MainWindowInterfaceWeakPtr = std::weak_ptr<MainWindowInterface>;
} // namespace aide::core

#endif // AIDE_MAIN_WINDOW_INTERFACE_HPP
