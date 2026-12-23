#include <memory>

#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QByteArray>
#include <QCloseEvent>

#include <aide/applicationconfig.hpp>

#include "help/showhelpusecase.hpp"
#include "mainwindow.hpp"
#include "mainwindowcontroller.hpp"
#include "mockurllauncher.hpp"
#include "nulllogger.hpp"
#include "spymainwindowcontrollers.hpp"

using aide::ApplicationConfig;
using aide::core::ShowHelpUseCase;
using aide::gui::MainWindow;
using aide::gui::MainWindowController;
using aide::test::MockUrlLauncher;
using aide::test::NullLogger;
using aide::test::SpyApplicationCloseController;
using aide::test::SpyMainWindowGeometryAndStateController;
using aide::test::SpyShowSettingsDialogController;

namespace
{
    ShowHelpUseCase inactiveHelp()
    {
        static const aide::core::SettingsPageRegistry noPages;
        return {ApplicationConfig{}, std::make_shared<MockUrlLauncher>(),
                std::make_shared<NullLogger>(), noPages};
    }
} // namespace

TEST_CASE("A main window controller handling a close request")
{
    QApplication::setApplicationName("aide_test");
    QApplication::setOrganizationName("aide_company");

    const auto mainWindow = std::make_shared<MainWindow>(
        std::make_shared<NullLogger>(), ApplicationConfig{}, nullptr);

    SpyApplicationCloseController closeController;
    SpyMainWindowGeometryAndStateController saveController;
    SpyShowSettingsDialogController settingsController;

    const auto showHelpUseCase = inactiveHelp();

    const MainWindowController controller(
        mainWindow, closeController, saveController, settingsController,
        std::make_shared<MockUrlLauncher>(), showHelpUseCase);

    const QByteArray geometry("geometry-bytes");
    const QByteArray state("state-bytes");

    SECTION("accepts the close event and saves geometry when close is allowed")
    {
        closeController.allowClose = true;

        QCloseEvent event;
        controller.onUserWantsToQuitApplication(&event, geometry, state);

        REQUIRE(event.isAccepted());
        REQUIRE(saveController.saveCalled);
        REQUIRE(saveController.lastGeometry == geometry);
        REQUIRE(saveController.lastState == state);
    }

    SECTION(
        "ignores the close event and does not save geometry when close is "
        "not allowed")
    {
        closeController.allowClose = false;

        QCloseEvent event;
        controller.onUserWantsToQuitApplication(&event, geometry, state);

        REQUIRE_FALSE(event.isAccepted());
        REQUIRE_FALSE(saveController.saveCalled);
    }
}

TEST_CASE("A main window controller told the main window geometry changed")
{
    QApplication::setApplicationName("aide_test");
    QApplication::setOrganizationName("aide_company");

    const auto mainWindow = std::make_shared<MainWindow>(
        std::make_shared<NullLogger>(), ApplicationConfig{}, nullptr);

    const SpyApplicationCloseController closeController;
    SpyMainWindowGeometryAndStateController saveController;
    SpyShowSettingsDialogController settingsController;

    const auto showHelpUseCase = inactiveHelp();

    const MainWindowController controller(
        mainWindow, closeController, saveController, settingsController,
        std::make_shared<MockUrlLauncher>(), showHelpUseCase);

    const QByteArray geometry("geometry-bytes");
    const QByteArray state("state-bytes");

    SECTION("saves geometry and state")
    {
        controller.onMainWindowGeometryChanged(geometry, state);

        REQUIRE(saveController.saveCalled);
        REQUIRE(saveController.lastGeometry == geometry);
        REQUIRE(saveController.lastState == state);
    }
}

TEST_CASE(
    "A main window controller handling a request to show the settings "
    "dialog")
{
    QApplication::setApplicationName("aide_test");
    QApplication::setOrganizationName("aide_company");

    const auto mainWindow = std::make_shared<MainWindow>(
        std::make_shared<NullLogger>(), ApplicationConfig{}, nullptr);

    const SpyApplicationCloseController closeController;
    SpyMainWindowGeometryAndStateController saveController;
    SpyShowSettingsDialogController settingsController;

    const auto showHelpUseCase = inactiveHelp();

    const MainWindowController controller(
        mainWindow, closeController, saveController, settingsController,
        std::make_shared<MockUrlLauncher>(), showHelpUseCase);

    SECTION("delegates to the show settings dialog interactor")
    {
        controller.onUserWantsToShowSettingsDialog();

        REQUIRE(settingsController.showCalled);
    }
}

TEST_CASE("A main window controller handling a request to report a bug")
{
    QApplication::setApplicationName("aide_test");
    QApplication::setOrganizationName("aide_company");

    const auto mainWindow = std::make_shared<MainWindow>(
        std::make_shared<NullLogger>(), ApplicationConfig{}, nullptr);

    const SpyApplicationCloseController closeController;
    SpyMainWindowGeometryAndStateController saveController;
    SpyShowSettingsDialogController settingsController;

    const auto urlLauncher = std::make_shared<MockUrlLauncher>();

    const auto showHelpUseCase = inactiveHelp();

    const MainWindowController controller(mainWindow, closeController,
                                          saveController, settingsController,
                                          urlLauncher, showHelpUseCase);

    SECTION(
        "asks the launcher supplied at construction time to open the bug "
        "report URL, instead of the default OS-backed launcher")
    {
        controller.onUserWantsToReportBug();

        REQUIRE(urlLauncher->lastRequestedUrl.has_value());
    }
}
