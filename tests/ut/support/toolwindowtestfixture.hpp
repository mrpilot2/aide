#ifndef AIDE_TOOL_WINDOW_TEST_FIXTURE_HPP
#define AIDE_TOOL_WINDOW_TEST_FIXTURE_HPP

// Shared fixture and helpers of the Tool Window [Application] tests
// (toolwindow*, log and notifications Tool Window tests in
// ut.aide.application).

#include <array>
#include <cstdlib>
#include <functional>
#include <memory>

#include <catch2/catch_test_macros.hpp>

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QCoreApplication>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QMouseEvent>
#include <QPoint>
#include <QPointer>
#include <QSplitterHandle>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QTimer>
#include <QWidget>

#include <aide/application.hpp>
#include <aide/applicationconfig.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/mainwindowinterface.hpp>
#include <aide/toolwindowmanagerinterface.hpp>

#include "mockurllauncher.hpp"
#include "storedsettingsguard.hpp"

// Skips the current test when aIDE is built without the Tool Windows
// component; a no-op otherwise. A macro because SKIP is one.
// NOLINTBEGIN(cppcoreguidelines-macro-usage)
#ifdef AIDE_TEST_TOOL_WINDOWS_BUILT
#define AIDE_SKIP_WITHOUT_TOOL_WINDOWS() static_cast<void>(0)
#else
#define AIDE_SKIP_WITHOUT_TOOL_WINDOWS()                                       \
    SKIP("aIDE is built without the Tool Windows component")
#endif
// NOLINTEND(cppcoreguidelines-macro-usage)

namespace aide::test
{
    /// What a test needs before its Application is constructed.
    struct ToolWindowTestSetup
    {
        /// Empty the stored settings first (and again at the end); see
        /// StoredSettingsGuard.
        bool emptySettings{false};
        /// Open URLs through launcher, a MockUrlLauncher.
        bool mockLauncher{false};
    };

    /**
     * @brief An aide::Application for a Tool Window test, with the test
     * organization and application names and console logging off.
     */
    struct ToolWindowTestApplication
    {
        /// The config of a test Application: Tool Windows on unless
        /// @p toolWindows says otherwise. Sets the names first, which the
        /// Application needs before it is constructed.
        static aide::ApplicationConfig prepare(bool toolWindows = true)
        {
            aide::Application::disableLoggingToConsole();
            aide::Application::setApplicationName(TEST_APPLICATION);
            aide::Application::setOrganizationName(TEST_ORGANIZATION);
            return aide::ApplicationConfig{}.setEnabled(
                aide::ApplicationConfig::Feature::ToolWindows, toolWindows);
        }

        explicit ToolWindowTestApplication(
            const aide::ApplicationConfig& config = prepare(),
            ToolWindowTestSetup setup             = {})
            : settingsGuard{setup.emptySettings
                                ? std::make_unique<StoredSettingsGuard>()
                                : nullptr}
            , app{numberOfArgs, appName.data(),
                  setup.mockLauncher ? withLauncher(config, launcher) : config}
        {}

        [[nodiscard]] aide::ToolWindowManagerInterface& manager() const
        {
            return app.toolWindowManager();
        }

        [[nodiscard]] aide::core::MainWindowInterface& mainWindow() const
        {
            return *app.mainWindow();
        }

        void showMainWindow() const
        {
            mainWindow().show();
            mainWindow().activateWindow();
            REQUIRE(QTest::qWaitForWindowActive(&mainWindow()));
        }

        /// The action registered under @p id; fails the test if there is
        /// none.
        [[nodiscard]] QAction* action(const HierarchicalId& id) const
        {
            auto* const found =
                app.actionRegistry()->action(id).value_or(nullptr);
            REQUIRE(found != nullptr);
            return found;
        }

        /// Closes the main window as the user would, which stores the
        /// arrangement.
        void exit() const { REQUIRE(mainWindow().close()); }

        std::unique_ptr<StoredSettingsGuard> settingsGuard;
        std::shared_ptr<MockUrlLauncher> launcher{
            std::make_shared<MockUrlLauncher>()};
        int numberOfArgs{1};
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast)
        std::array<char*, 1> appName{{const_cast<char*>(TEST_APPLICATION)}};
        aide::Application app;

    private:
        static aide::ApplicationConfig withLauncher(
            aide::ApplicationConfig config,
            const std::shared_ptr<MockUrlLauncher>& launcher)
        {
            config.setUrlLauncher(launcher);
            return config;
        }
    };

    // --- Widgets ---------------------------------------------------------

    /// The first visible button called @p name in @p window.
    inline QAbstractButton* visibleButton(const QWidget& window,
                                          const QString& name)
    {
        for (auto* button : window.findChildren<QAbstractButton*>(name)) {
            if (button->isVisible()) { return button; }
        }
        return nullptr;
    }

    /// The visible Tool Window Bar button of @p id.
    inline QAbstractButton* barButton(const QWidget& window,
                                      const HierarchicalId& id)
    {
        return visibleButton(
            window,
            QString("aide_toolWindowBarButton/%1").arg(id.name().c_str()));
    }

    /// The visible Tool Window Bar button of the Tool Window with the
    /// single-level ID @p name.
    inline QAbstractButton* barButton(const QWidget& window, const char* name)
    {
        return visibleButton(window,
                             QString("aide_toolWindowBarButton/%1").arg(name));
    }

    /// The visible "⋮" options button of @p id.
    inline QAbstractButton* optionsButton(const QWidget& window,
                                          const HierarchicalId& id)
    {
        return visibleButton(
            window,
            QString("aide_toolWindowOptions/%1").arg(id.name().c_str()));
    }

    /// The visible title bar of @p id, which a user drags.
    inline QWidget* titleBar(const QWidget& window, const HierarchicalId& id)
    {
        const auto name =
            QString("aide_toolWindowTitleBar/%1").arg(id.name().c_str());
        for (auto* widget : window.findChildren<QWidget*>(name)) {
            if (widget->isVisible()) { return widget; }
        }
        return nullptr;
    }

    // --- Menus -----------------------------------------------------------

    /// The texts of @p menu's entries, an empty string for a separator.
    inline QStringList entries(const QMenu& menu)
    {
        QStringList texts;
        for (const auto* action : menu.actions()) {
            texts << (action->isSeparator() ? QString{} : action->text());
        }
        return texts;
    }

    /// The texts of the checked entries of @p menu.
    inline QStringList checkedEntries(const QMenu& menu)
    {
        QStringList texts;
        for (const auto* action : menu.actions()) {
            if (action->isChecked()) { texts << action->text(); }
        }
        return texts;
    }

    /// The entry of @p menu with the text @p text, or null.
    inline QAction* entry(const QMenu& menu, const QString& text)
    {
        for (auto* action : menu.actions()) {
            if (action->text() == text) { return action; }
        }
        return nullptr;
    }

    /// The submenu of @p menu with the title @p text, or null.
    inline QMenu* submenu(const QMenu& menu, const QString& text)
    {
        const auto* const action = entry(menu, text);
        return action == nullptr ? nullptr : action->menu();
    }

    /// The main window's Window menu, or null.
    inline QMenu* windowMenu(const QMainWindow& window)
    {
        if (window.menuBar() == nullptr) { return nullptr; }
        for (const auto* action : window.menuBar()->actions()) {
            if (action->text() == "&Window") { return action->menu(); }
        }
        return nullptr;
    }

    /// What a popup menu showed when it was opened: the menu itself and its
    /// entries' texts (an empty string for a separator).
    struct OpenedMenu
    {
        QPointer<QMenu> menu;
        QStringList entries;
    };

    /**
     * @brief Records and closes the popup menu @p open opens.
     *
     * @p inspect runs on the open menu before it closes. Works for menus that
     * block in exec() as well as for popup().
     */
    inline OpenedMenu openMenu(const std::function<void()>& open,
                               const std::function<void(QMenu&)>& inspect = {})
    {
        OpenedMenu opened;
        bool seen{false};
        QTimer timer;
        timer.setInterval(0);
        QObject::connect(&timer, &QTimer::timeout, &timer, [&] {
            auto* menu =
                qobject_cast<QMenu*>(QApplication::activePopupWidget());
            if (menu == nullptr) { return; }
            opened.menu    = menu;
            opened.entries = entries(*menu);
            if (inspect) { inspect(*menu); }
            seen = true;
            timer.stop();
            menu->close();
        });
        timer.start();
        open();
        REQUIRE(QTest::qWaitFor([&] { return seen; }));
        return opened;
    }

    /// Opens the options menu of @p id through its "⋮" button.
    inline OpenedMenu openOptionsMenu(
        const QWidget& window, const HierarchicalId& id,
        const std::function<void(QMenu&)>& inspect = {})
    {
        // A title bar that was just created shows its buttons a moment
        // later.
        QAbstractButton* button{nullptr};
        REQUIRE(QTest::qWaitFor([&] {
            button = optionsButton(window, id);
            return button != nullptr;
        }));
        return openMenu([button] { button->click(); }, inspect);
    }

    /// Picks "Remove from Sidebar" in the options menu of the visible @p id.
    inline void removeFromBar(const QWidget& window, const HierarchicalId& id)
    {
        QPointer<QAction> remove;
        openOptionsMenu(window, id, [&remove](const QMenu& menu) {
            remove = entry(menu, "Remove from Sidebar");
        });
        REQUIRE(remove != nullptr);
        remove->trigger();
    }

    // --- Dragging and sizes ----------------------------------------------

    /// The splitter handle a user drags to resize a Left Tool Window: the
    /// vertical one just right of its content.
    inline QSplitterHandle* handleRightOf(const QWidget& window,
                                          const QWidget& content)
    {
        constexpr int reach{20};
        const int contentRight =
            content.mapTo(&window, QPoint{content.width(), 0}).x();
        for (auto* handle : window.findChildren<QSplitterHandle*>()) {
            if (!handle->isVisible() ||
                handle->orientation() != Qt::Horizontal) {
                continue;
            }
            // Qt widens the grab area of a 1 px handle, so it may start
            // before the edge of the content.
            const int left  = handle->mapTo(&window, QPoint{0, 0}).x();
            const int right = left + handle->width();
            if (right > contentRight && left <= contentRight + reach) {
                return handle;
            }
        }
        return nullptr;
    }

    /// Drags @p handle @p distance pixels to the right (left if negative).
    inline void dragHorizontally(QSplitterHandle& handle, int distance)
    {
        const QPoint start = handle.rect().center();
        const QPoint end   = start + QPoint{distance, 0};
        QMouseEvent press{
            QEvent::MouseButtonPress, start,          handle.mapToGlobal(start),
            Qt::LeftButton,           Qt::LeftButton, Qt::NoModifier};
        QMouseEvent move{QEvent::MouseMove,       end,
                         handle.mapToGlobal(end), Qt::NoButton,
                         Qt::LeftButton,          Qt::NoModifier};
        QMouseEvent release{QEvent::MouseButtonRelease,
                            end,
                            handle.mapToGlobal(end),
                            Qt::LeftButton,
                            Qt::NoButton,
                            Qt::NoModifier};
        QCoreApplication::sendEvent(&handle, &press);
        QCoreApplication::sendEvent(&handle, &move);
        QCoreApplication::sendEvent(&handle, &release);
    }

    /// Drags @p title with the left mouse button and drops it at @p end, in
    /// @p title's coordinates.
    inline void dragTitleBar(QWidget& title, QPoint end)
    {
        QTest::mousePress(&title, Qt::LeftButton, {}, title.rect().center());
        QTest::mouseMove(&title, end);
        QTest::mouseRelease(&title, Qt::LeftButton, {}, end);
        QCoreApplication::processEvents();
    }

    /// The content sits inside the dock widget's frame, so sizes are
    /// compared with a few pixels' tolerance.
    inline constexpr int FRAME_TOLERANCE{8};

    inline bool hasWidth(const QWidget& widget, int width)
    {
        return std::abs(widget.width() - width) <= FRAME_TOLERANCE;
    }

    inline bool hasHeight(const QWidget& widget, int height)
    {
        return std::abs(widget.height() - height) <= FRAME_TOLERANCE;
    }
} // namespace aide::test

#endif // AIDE_TOOL_WINDOW_TEST_FIXTURE_HPP
