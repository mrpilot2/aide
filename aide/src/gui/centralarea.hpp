#ifndef AIDE_CENTRAL_AREA_HPP
#define AIDE_CENTRAL_AREA_HPP

#include <memory>

class QMainWindow;
class QWidget;

namespace aide::core
{
    class ToolWindowView;
} // namespace aide::core

namespace aide::gui
{
    /**
     * @brief Where the main window keeps the client's central widget.
     *
     * Without Tool Windows that is QMainWindow's own central slot; with them
     * it is the central area of the docking layout. Either way the semantics
     * are QMainWindow's: setContent() deletes the previous content,
     * takeContent() hands it to the caller.
     */
    class CentralArea
    {
    public:
        CentralArea()                              = default;
        virtual ~CentralArea()                     = default;
        CentralArea(const CentralArea&)            = delete;
        CentralArea& operator=(const CentralArea&) = delete;
        CentralArea(CentralArea&&)                 = delete;
        CentralArea& operator=(CentralArea&&)      = delete;

        [[nodiscard]] virtual QWidget* content() const = 0;
        virtual void setContent(QWidget* widget)       = 0;
        virtual QWidget* takeContent()                 = 0;

        /// Where Tool Windows are shown; null without Tool Windows.
        [[nodiscard]] virtual core::ToolWindowView* toolWindowView() const
        {
            return nullptr;
        }
    };

    /**
     * @brief Creates the central area for @p mainWindow: the docking layout
     * when @p toolWindows is set (only passed when the Tool Windows component
     * is built and the feature is on), QMainWindow's central slot otherwise.
     * Keeps @p mainWindow's current central widget as the initial content.
     */
    std::unique_ptr<CentralArea> createCentralArea(QMainWindow& mainWindow,
                                                   bool toolWindows);
} // namespace aide::gui

#endif // AIDE_CENTRAL_AREA_HPP
