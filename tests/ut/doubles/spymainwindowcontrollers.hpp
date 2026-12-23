#ifndef AIDE_SPY_MAIN_WINDOW_CONTROLLERS_HPP
#define AIDE_SPY_MAIN_WINDOW_CONTROLLERS_HPP

#include <memory>

#include <QByteArray>

#include <aide/applicationconfig.hpp>
#include <aide/hierarchicalid.hpp>

#include "help/showhelpusecase.hpp"
#include "mainwindow/applicationclosecontroller.hpp"
#include "mainwindow/mainwindowgeometryandstatecontroller.hpp"
#include "mainwindowcontroller.hpp"
#include "mockurllauncher.hpp"
#include "nulllogger.hpp"
#include "settings/showsettingsdialogcontroller.hpp"

namespace aide::test
{
    class SpyApplicationCloseController
        : public aide::core::ApplicationCloseController
    {
    public:
        bool allowClose{true};

        [[nodiscard]] bool isCloseAllowed() const override
        {
            return allowClose;
        }
    };

    class SpyMainWindowGeometryAndStateController
        : public aide::core::MainWindowGeometryAndStateController
    {
    public:
        bool saveCalled{false};
        QByteArray lastGeometry;
        QByteArray lastState;

        void saveGeometryAndState(const QByteArray& geometry,
                                  const QByteArray& state) override
        {
            saveCalled   = true;
            lastGeometry = geometry;
            lastState    = state;
        }

        void restoreGeometryAndState() override {}
    };

    class SpyShowSettingsDialogController
        : public aide::core::ShowSettingsDialogController
    {
    public:
        bool showCalled{false};
        bool showWithSelectedGroupCalled{false};

        void showSettingsDialog() override { showCalled = true; }

        void showSettingsDialog(
            const aide::HierarchicalId& /*selectedGroup*/) override
        {
            showWithSelectedGroupCalled = true;
        }
    };

    // A real MainWindowController backed by the spies above, for tests that
    // exercise MainWindow itself. MainWindow wires its actions to the
    // controller, so handing it nullptr instead makes every connect() fail
    // with a Qt warning and leaves the actions dangling. Declare it before the
    // MainWindow so the spies the controller references outlive the window.
    struct SpyMainWindowControllerSet
    {
        SpyApplicationCloseController closeController;
        SpyMainWindowGeometryAndStateController geometryAndStateController;
        SpyShowSettingsDialogController settingsDialogController;
        aide::core::SettingsPageRegistry noPages;
        aide::core::ShowHelpUseCase showHelpUseCase{
            aide::ApplicationConfig{},
            std::make_shared<aide::test::MockUrlLauncher>(),
            std::make_shared<aide::test::NullLogger>(), noPages};
        aide::gui::MainWindowControllerPtr controller{
            std::make_shared<aide::gui::MainWindowController>(
                nullptr, closeController, geometryAndStateController,
                settingsDialogController,
                std::make_shared<aide::test::MockUrlLauncher>(),
                showHelpUseCase)};
    };
} // namespace aide::test

#endif // AIDE_SPY_MAIN_WINDOW_CONTROLLERS_HPP
