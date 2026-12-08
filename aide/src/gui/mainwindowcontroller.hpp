
#ifndef AIDE_MAIN_WINDOW_CONTROLLER_HPP
#define AIDE_MAIN_WINDOW_CONTROLLER_HPP

#include <memory>

#include <QObject>

#include <aide/urllauncherinterface.hpp>
#include <settings/showsettingsdialogcontroller.hpp>

class QByteArray;
class QCloseEvent;

namespace aide::core
{
    class ApplicationCloseController;
    class MainWindowGeometryAndStateController;
    class ShowHelpUseCase;
} // namespace aide::core

namespace aide::gui
{
    class MainWindow;

    class MainWindowController : public QObject
    {
        Q_OBJECT
    public:
        explicit MainWindowController(
            std::shared_ptr<MainWindow> mainWindow,
            const aide::core::ApplicationCloseController& closeUseCase,
            aide::core::MainWindowGeometryAndStateController& saveUseCase,
            core::ShowSettingsDialogController& settingsDialogUseCase,
            aide::UrlLauncherPtr urlLauncher,
            const aide::core::ShowHelpUseCase& showHelpUseCase);

        void onUserWantsToQuitApplication(QCloseEvent* event,
                                          const QByteArray& geometry,
                                          const QByteArray& state) const;

        // The main window moved, was resized or changed its window state;
        // it calls this shortly after the last such change.
        void onMainWindowGeometryChanged(const QByteArray& geometry,
                                         const QByteArray& state) const;

        // Not a member of the instance's state, so it is a plain static
        // method rather than an instance slot; it is still connected via
        // the new-style pointer-based connect() with the controller
        // instance supplied as the context object.
        static void onUserWantsToShowLogInFileManager();

        // Uses the launcher supplied at construction time (the consumer's
        // ApplicationConfig override, or the default OS-backed launcher),
        // so it is an instance method rather than the static one above.
        void onUserWantsToReportBug() const;

        // Help -> Help Contents: opens the Help Base URL root.
        void onUserWantsToShowHelpContents() const;

        // Context Help: opens the focused widget's resolved topic, else Help
        // Contents.
        void onUserWantsToShowContextHelp() const;

    public slots:
        void onUserWantsToShowSettingsDialog() const;

        // NotificationView's settingsRequested()/groupSettingsRequested()
        // (#155): opens Settings with the built-in Notifications page
        // pre-selected, instead of falling back to the last-selected page.
        void onUserWantsToShowNotificationSettings() const;

        void onUserWantsToShowAboutAideDialog() const;

    private:
        std::shared_ptr<MainWindow> m_mainWindow;

        const aide::core::ApplicationCloseController&
            applicationCloseInteractor;
        aide::core::MainWindowGeometryAndStateController&
            saveGeometryAndStateInteractor;

        aide::core::ShowSettingsDialogController& showSettingsDialogInteractor;

        aide::UrlLauncherPtr m_urlLauncher;

        const aide::core::ShowHelpUseCase& m_showHelpUseCase;
    };

    using MainWindowControllerPtr = std::shared_ptr<MainWindowController>;
} // namespace aide::gui

#endif // AIDE_MAIN_WINDOW_CONTROLLER_HPP
