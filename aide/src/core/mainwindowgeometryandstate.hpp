#ifndef AIDE_MAIN_WINDOW_GEOMETRY_AND_STATE_HPP
#define AIDE_MAIN_WINDOW_GEOMETRY_AND_STATE_HPP

#include <aide/mainwindowinterface.hpp>

#include "mainwindowgeometryandstatecontroller.hpp"

namespace aide
{
    class SettingsInterface;
} // namespace aide

namespace aide::core
{
    class ToolWindowManager;

    /**
     * @brief Saves the main window's geometry and state on exit and restores
     * them on start. With Tool Windows on it also saves their arrangement
     * through @p toolWindows; the Tool Window Manager restores that itself.
     */
    class MainWindowGeometryAndState
        : public MainWindowGeometryAndStateController
    {
    public:
        MainWindowGeometryAndState(MainWindowInterfaceWeakPtr v,
                                   SettingsInterface& unversionableSettings,
                                   ToolWindowManager* toolWindows = nullptr);

        void saveGeometryAndState(const QByteArray& geometry,
                                  const QByteArray& state) override;

        void restoreGeometryAndState() override;

    private:
        MainWindowInterfaceWeakPtr view;
        SettingsInterface& settings;
        ToolWindowManager* m_toolWindows{nullptr};
    };
} // namespace aide::core

#endif // AIDE_MAIN_WINDOW_GEOMETRY_AND_STATE_HPP
