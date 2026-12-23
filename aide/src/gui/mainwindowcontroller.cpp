#include "mainwindowcontroller.hpp"

#include <utility>

#include <QCloseEvent>

#include <aide/aideconstants.hpp>
#include <aide/logger/loggerfactory.hpp>

#include "about/aboutaideusecase.hpp"
#include "about/reportbugusecase.hpp"
#include "aboutaidedialog.hpp"
#include "contexthelptopic.hpp"
#include "help/showhelpusecase.hpp"
#include "logging/showloginfilemanagerusecase.hpp"
#include "mainwindow.hpp"
#include "mainwindow/applicationclosecontroller.hpp"
#include "mainwindow/mainwindowgeometryandstatecontroller.hpp"
#include "platform/osfilemanagerlauncher.hpp"

using aide::constants::CONSTANTS;
using aide::core::AboutAideUseCase;
using aide::core::ApplicationCloseController;
using aide::core::MainWindowGeometryAndStateController;
using aide::core::ShowSettingsDialogController;
using aide::gui::MainWindowController;

MainWindowController::MainWindowController(
    std::shared_ptr<MainWindow> mainWindow,
    const ApplicationCloseController& closeUseCase,
    MainWindowGeometryAndStateController& saveUseCase,
    ShowSettingsDialogController& settingsDialogUseCase,
    aide::UrlLauncherPtr urlLauncher,
    const core::ShowHelpUseCase& showHelpUseCase)
    : m_mainWindow(std::move(mainWindow))
    , applicationCloseInteractor(closeUseCase)
    , saveGeometryAndStateInteractor(saveUseCase)
    , showSettingsDialogInteractor(settingsDialogUseCase)
    , m_urlLauncher(std::move(urlLauncher))
    , m_showHelpUseCase(showHelpUseCase)
{}

void MainWindowController::onUserWantsToQuitApplication(
    QCloseEvent* event, const QByteArray& geometry,
    const QByteArray& state) const
{
    if (applicationCloseInteractor.isCloseAllowed()) {
        saveGeometryAndStateInteractor.saveGeometryAndState(geometry, state);
        event->accept();
    } else {
        event->ignore();
    }
}

void MainWindowController::onMainWindowGeometryChanged(
    const QByteArray& geometry, const QByteArray& state) const
{
    saveGeometryAndStateInteractor.saveGeometryAndState(geometry, state);
}

void MainWindowController::onUserWantsToShowSettingsDialog() const
{
    showSettingsDialogInteractor.showSettingsDialog();
}

void MainWindowController::onUserWantsToShowNotificationSettings() const
{
    showSettingsDialogInteractor.showSettingsDialog(
        CONSTANTS().SETTINGS_NOTIFICATIONS);
}

void MainWindowController::onUserWantsToShowAboutAideDialog() const
{
    const auto dialog = std::make_shared<AboutAideDialog>(m_mainWindow.get());
    const AboutAideUseCase useCase(
        dialog, core::LoggerFactory::createLogger("AboutAide"));
    useCase.showAboutAideInformation();
}

void MainWindowController::onUserWantsToShowLogInFileManager()
{
    const auto launcher = std::make_shared<core::OsFileManagerLauncher>();
    const core::ShowLogInFileManagerUseCase useCase(
        launcher, core::LoggerFactory::createLogger("ShowLogInFileManager"));
    useCase.showLogInFileManager();
}

void MainWindowController::onUserWantsToReportBug() const
{
    const core::ReportBugUseCase useCase(
        m_urlLauncher, core::LoggerFactory::createLogger("ReportBug"));
    useCase.reportBug();
}

void MainWindowController::onUserWantsToShowHelpContents() const
{
    m_showHelpUseCase.showHelpContents();
}

void MainWindowController::onUserWantsToShowContextHelp() const
{
    m_showHelpUseCase.showContextHelp(focusedContextHelpTopic());
}
