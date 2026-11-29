#include <array>

#include <catch2/catch_test_macros.hpp>

#include <QCoreApplication>
#include <QEvent>
#include <QLabel>
#include <QPointer>
#include <QTest>

#include <aide/application.hpp>
#include <aide/applicationconfig.hpp>
#include <aide/gui/widgets/banner.hpp>

using Feature = aide::ApplicationConfig::Feature;

namespace
{
    // An Application that asks for Tool Windows. Without the Tool Windows
    // build component the request has no effect, so every test here also
    // states that the main window behaves as before in such a build.
    struct ToolWindowsApplication
    {
        static aide::ApplicationConfig prepare()
        {
            aide::Application::disableLoggingToConsole();
            aide::Application::setApplicationName("aide_test");
            aide::Application::setOrganizationName("aide_company");
            return aide::ApplicationConfig{}.setEnabled(Feature::ToolWindows,
                                                        true);
        }

        [[nodiscard]] aide::core::MainWindowInterface& mainWindow() const
        {
            return *app.mainWindow();
        }

        void showMainWindow() const
        {
            mainWindow().show();
            REQUIRE(QTest::qWaitForWindowExposed(&mainWindow()));
        }

        int numberOfArgs{1};
        // NOLINTNEXTLINE
        std::array<char*, 1> appName{{const_cast<char*>("aide_test")}};
        aide::Application app{numberOfArgs, appName.data(), prepare()};
    };

    int topInWindow(const QWidget& widget, const QWidget& window)
    {
        return widget.mapTo(&window, QPoint{0, 0}).y();
    }
} // namespace

TEST_CASE("With Tool Windows on, the client's central widget is shown",
          "[Application]")
{
    const ToolWindowsApplication fixture;
    auto* const content = new QLabel("central content");

    fixture.mainWindow().setCentralWidget(content);
    fixture.showMainWindow();

    REQUIRE(fixture.mainWindow().centralWidget() == content);
    REQUIRE(fixture.mainWindow().isAncestorOf(content));
    REQUIRE(content->isVisible());
}

TEST_CASE("With Tool Windows on, a new central widget replaces the old one",
          "[Application]")
{
    const ToolWindowsApplication fixture;
    const QPointer<QLabel> first{new QLabel("first")};
    auto* const second = new QLabel("second");

    fixture.mainWindow().setCentralWidget(first);
    fixture.mainWindow().setCentralWidget(second);
    fixture.showMainWindow();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    REQUIRE(first.isNull());
    REQUIRE(fixture.mainWindow().centralWidget() == second);
    REQUIRE(second->isVisible());
}

TEST_CASE("With Tool Windows on, Banners appear above the central content",
          "[Application]")
{
    const ToolWindowsApplication fixture;
    auto* const content = new QLabel("central content");
    fixture.mainWindow().setCentralWidget(content);

    auto* const banner = fixture.mainWindow().addBanner(
        aide::NotificationType::Warning, "Disk space low");
    fixture.showMainWindow();

    REQUIRE(banner->isVisible());
    REQUIRE(content->isVisible());
    REQUIRE(topInWindow(*banner, fixture.mainWindow()) <
            topInWindow(*content, fixture.mainWindow()));
}

TEST_CASE("With Tool Windows on, a removed Banner leaves the central content",
          "[Application]")
{
    const ToolWindowsApplication fixture;
    auto* const content = new QLabel("central content");
    fixture.mainWindow().setCentralWidget(content);
    auto* const banner = fixture.mainWindow().addBanner(
        aide::NotificationType::Information, "Indexing");

    fixture.mainWindow().removeBanner(banner);
    fixture.showMainWindow();

    REQUIRE(
        fixture.mainWindow().findChildren<aide::widgets::Banner*>().isEmpty());
    REQUIRE(content->isVisible());
}

TEST_CASE("With Tool Windows on, a docking area hosts the central content",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const ToolWindowsApplication fixture;
    auto* const content = new QLabel("central content");

    fixture.mainWindow().setCentralWidget(content);

    // QMainWindow's own central slot belongs to the docking area now; the
    // client's content sits inside it.
    const QMainWindow& window = fixture.mainWindow();
    REQUIRE(window.centralWidget() != nullptr);
    REQUIRE(window.centralWidget() != content);
    REQUIRE(window.centralWidget()->isAncestorOf(content));
}
