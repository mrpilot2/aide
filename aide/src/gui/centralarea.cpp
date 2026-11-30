#include "centralarea.hpp"

#include <QMainWindow>

#ifdef AIDE_HAS_TOOL_WINDOWS
#include "toolwindows/dockingcentralarea.hpp"
#endif

namespace
{
    class MainWindowCentralArea : public aide::gui::CentralArea
    {
    public:
        explicit MainWindowCentralArea(QMainWindow& mainWindow)
            : m_mainWindow{mainWindow}
        {}

        [[nodiscard]] QWidget* content() const override
        {
            return m_mainWindow.QMainWindow::centralWidget();
        }

        void setContent(QWidget* widget) override
        {
            m_mainWindow.QMainWindow::setCentralWidget(widget);
        }

        QWidget* takeContent() override
        {
            return m_mainWindow.QMainWindow::takeCentralWidget();
        }

    private:
        QMainWindow& m_mainWindow;
    };
} // namespace

std::unique_ptr<aide::gui::CentralArea> aide::gui::createCentralArea(
    QMainWindow& mainWindow, [[maybe_unused]] bool toolWindows)
{
#ifdef AIDE_HAS_TOOL_WINDOWS
    if (toolWindows) {
        return std::make_unique<DockingCentralArea>(mainWindow);
    }
#endif
    return std::make_unique<MainWindowCentralArea>(mainWindow);
}
