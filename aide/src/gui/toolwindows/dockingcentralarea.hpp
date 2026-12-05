#ifndef AIDE_DOCKING_CENTRAL_AREA_HPP
#define AIDE_DOCKING_CENTRAL_AREA_HPP

#include <memory>

#include <QPointer>

#include "../centralarea.hpp"
#include "toolwindowbar.hpp"

class QVBoxLayout;

namespace ads
{
    class CDockManager;
} // namespace ads

namespace aide::gui
{
    class DockingToolWindowView;

    /**
     * @brief The central area of the Tool Windows docking layout.
     *
     * Makes an ADS dock manager, framed by the three Tool Window Bars, the
     * main window's central widget and puts the client's content into the
     * dock manager's central dock widget. The
     * content sits in a host widget of its own: ADS keeps a plain pointer to
     * its dock widget's widget, which would dangle if the client deleted its
     * central widget, while the host's layout tracks such a deletion.
     *
     * Only this adapter (and later ones in toolwindows/) talks to ADS
     * (ADR 0003).
     */
    class DockingCentralArea : public CentralArea
    {
    public:
        explicit DockingCentralArea(QMainWindow& mainWindow);
        ~DockingCentralArea() override;
        DockingCentralArea(const DockingCentralArea&)            = delete;
        DockingCentralArea& operator=(const DockingCentralArea&) = delete;
        DockingCentralArea(DockingCentralArea&&)                 = delete;
        DockingCentralArea& operator=(DockingCentralArea&&)      = delete;

        [[nodiscard]] QWidget* content() const override;
        void setContent(QWidget* widget) override;
        QWidget* takeContent() override;
        [[nodiscard]] core::ToolWindowView* toolWindowView() const override;

    private:
        DockingCentralArea(QMainWindow& mainWindow, QWidget* initialContent);

        void replaceContent(QWidget* widget);

        QWidget* m_frame{nullptr};
        ads::CDockManager* m_dockManager{nullptr};
        ToolWindowBars m_bars;
        QWidget* m_host{nullptr};
        QVBoxLayout* m_hostLayout{nullptr};
        QPointer<QWidget> m_content;
        std::unique_ptr<DockingToolWindowView> m_toolWindowView;
    };
} // namespace aide::gui

#endif // AIDE_DOCKING_CENTRAL_AREA_HPP
