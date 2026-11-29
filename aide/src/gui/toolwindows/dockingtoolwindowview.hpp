#ifndef AIDE_DOCKING_TOOL_WINDOW_VIEW_HPP
#define AIDE_DOCKING_TOOL_WINDOW_VIEW_HPP

#include <map>
#include <memory>
#include <optional>
#include <string>

#include <QObject>
#include <QPointer>

#include "toolwindows/toolwindowview.hpp"

class QAction;
class QMainWindow;

namespace ads
{
    class CDockAreaWidget;
    class CDockManager;
    class CDockWidget;
} // namespace ads

namespace aide::gui
{
    class ToolWindowDragController;

    /**
     * @brief Presents Tool Windows as ADS dock widgets around the central
     * area (ADR 0002, 0003).
     *
     * All Tool Windows at one place share one ADS dock area; the Tool Window
     * Manager keeps at most one of them open. A dock area for a place is
     * created next to the central area (Left, Right) or below everything
     * (Bottom), or next to the dock area of the same Anchor's other Split.
     * Dock widgets can't be dragged, floated or closed through ADS; the
     * title bar's hide button reports to the listener instead, and a
     * ToolWindowDragController drags them by their title bars onto the six
     * places only.
     */
    class DockingToolWindowView
        : public QObject
        , public core::ToolWindowView
    {
        Q_OBJECT
    public:
        DockingToolWindowView(QMainWindow& mainWindow,
                              ads::CDockManager& dockManager);
        ~DockingToolWindowView() override;
        DockingToolWindowView(const DockingToolWindowView&)            = delete;
        DockingToolWindowView& operator=(const DockingToolWindowView&) = delete;
        DockingToolWindowView(DockingToolWindowView&&)                 = delete;
        DockingToolWindowView& operator=(DockingToolWindowView&&)      = delete;

        void setListener(core::ToolWindowViewListener* listener) override;
        void addToolWindow(const ToolWindowDescriptor& descriptor,
                           QAction* activateAction) override;
        void setContent(const HierarchicalId& id, QWidget* content) override;
        void removeToolWindow(const HierarchicalId& id) override;
        void showToolWindow(const HierarchicalId& id,
                            core::ToolWindowPlace place) override;
        void hideToolWindow(const HierarchicalId& id) override;
        void focusToolWindow(const HierarchicalId& id) override;
        [[nodiscard]] bool hasFocus(const HierarchicalId& id) const override;

    protected:
        bool eventFilter(QObject* watched, QEvent* event) override;

    private:
        struct Entry
        {
            HierarchicalId id;
            QPointer<ads::CDockWidget> dockWidget;
            QPointer<QAction> activateAction;
            QPointer<QAction> hideAction;
            std::optional<core::ToolWindowPlace> place;
            std::optional<int> pendingSize;
        };

        void placeDockWidget(Entry& entry, core::ToolWindowPlace place);
        [[nodiscard]] ads::CDockAreaWidget* areaAt(core::ToolWindowPlace place,
                                                   const Entry& except) const;
        static void applyPendingSize(Entry& entry);
        [[nodiscard]] std::optional<HierarchicalId> toolWindowOfHandle(
            const QObject* handle) const;
        void onFocusChanged(QWidget* now);
        static void updateHideToolTip(const Entry& entry);

        [[nodiscard]] Entry* entry(const HierarchicalId& id);
        [[nodiscard]] const Entry* entry(const HierarchicalId& id) const;

        QMainWindow& m_mainWindow;
        ads::CDockManager& m_dockManager;
        core::ToolWindowViewListener* m_listener{nullptr};
        std::map<std::string, Entry> m_entries;
        std::unique_ptr<ToolWindowDragController> m_dragController;
    };
} // namespace aide::gui

#endif // AIDE_DOCKING_TOOL_WINDOW_VIEW_HPP
