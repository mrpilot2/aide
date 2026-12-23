#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <QAction>
#include <QCloseEvent>
#include <QTimer>
#include <QWidget>

#include <aide/aideconstants.hpp>
#include <aide/application.hpp>
#include <aide/closecheckregistryinterface.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/mainwindowinterface.hpp>
#include <aide/toolwindowdescriptor.hpp>
#include <aide/toolwindowmanagerinterface.hpp>

#include "toolwindowtestfixture.hpp"

using aide::CloseCheckAnswer;
using aide::constants::CONSTANTS;
using aide::test::ToolWindowTestApplication;

namespace
{
    // A running application with one Close Check, and no exit confirmation.
    struct CloseCheckApplication : ToolWindowTestApplication
    {
        explicit CloseCheckApplication(bool toolWindows = false)
            : ToolWindowTestApplication(prepare(toolWindows),
                                        {.emptySettings = true})
        {
            app.closeCheckRegistry().registerCloseCheck([this] {
                ++runs;
                return answer;
            });
        }

        // Triggers Quit in the running event loop. Returns the exit code of
        // the application, or STAYED_OPEN if Quit did not end it.
        [[nodiscard]] int quit() const
        {
            QTimer::singleShot(0, &mainWindow(), [this] {
                action(CONSTANTS().FILE_QUIT)->trigger();
                QTimer::singleShot(0, &mainWindow(),
                                   [] { QCoreApplication::exit(STAYED_OPEN); });
            });
            return aide::Application::exec();
        }

        static constexpr int STAYED_OPEN{42};

        CloseCheckAnswer answer{CloseCheckAnswer::GoOn};
        int runs{0};
    };

    // A client window that never closes.
    class RefusingWindow : public QWidget
    {
    protected:
        void closeEvent(QCloseEvent* event) override { event->ignore(); }
    };
} // namespace

TEST_CASE_METHOD(CloseCheckApplication,
                 "Closing the main window runs the Close Checks",
                 "[Application][CloseCheck]")
{
    showMainWindow();

    answer = CloseCheckAnswer::StayOpen;
    REQUIRE_FALSE(mainWindow().close());
    REQUIRE(mainWindow().isVisible());

    answer = CloseCheckAnswer::GoOn;
    REQUIRE(mainWindow().close());
    REQUIRE(runs == 2);
}

TEST_CASE_METHOD(CloseCheckApplication,
                 "A Close Check can keep the application open on Quit",
                 "[Application][CloseCheck]")
{
    answer = CloseCheckAnswer::StayOpen;

    SECTION("and leaves other windows open")
    {
        QWidget other;
        other.show();
        showMainWindow();

        REQUIRE(quit() == STAYED_OPEN);

        REQUIRE(mainWindow().isVisible());
        REQUIRE(other.isVisible());
    }

    SECTION("while the main window is hidden")
    {
        showMainWindow();
        mainWindow().hide();

        REQUIRE(quit() == STAYED_OPEN);
    }

    REQUIRE(runs == 1);
}

TEST_CASE_METHOD(CloseCheckApplication,
                 "Quit ends the application after asking each Close Check once",
                 "[Application][CloseCheck]")
{
    // Quit also ends an application with another window open.
    QWidget other;
    other.show();
    showMainWindow();

    REQUIRE(quit() == 0);
    REQUIRE(runs == 1);
}

TEST_CASE_METHOD(CloseCheckApplication,
                 "Another window that refuses to close stops Quit",
                 "[Application][CloseCheck]")
{
    RefusingWindow other;
    other.show();
    showMainWindow();

    REQUIRE(quit() == STAYED_OPEN);
    REQUIRE(mainWindow().isVisible());
    REQUIRE(other.isVisible());
}

TEST_CASE("Quit ends the application while a Tool Window floats",
          "[Application][CloseCheck][ToolWindows]")
{
    AIDE_SKIP_WITHOUT_TOOL_WINDOWS();

    const auto mode = GENERATE(aide::ToolWindowViewMode::Float,
                               aide::ToolWindowViewMode::Window);
    const CloseCheckApplication application{true};
    const aide::HierarchicalId project{"Project"};
    application.showMainWindow();
    REQUIRE(application.manager().registerToolWindow(
        aide::ToolWindowDescriptor(project, "Project")
            .setInitiallyVisible(true),
        new QWidget));
    application.manager().setViewMode(project, mode);
    REQUIRE(application.manager().isVisible(project));

    // With and without another window that Quit has to close.
    QWidget other;
    other.setVisible(GENERATE(false, true));

    REQUIRE(application.quit() == 0);
    REQUIRE(application.runs == 1);
    // Still visible, so it is shown again after a restart.
    REQUIRE(application.manager().isVisible(project));
}
