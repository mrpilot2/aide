#ifndef AIDE_DOCKING_TOOL_WINDOW_VIEW_HPP
#define AIDE_DOCKING_TOOL_WINDOW_VIEW_HPP

#include <array>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <QList>
#include <QObject>
#include <QPointer>
#include <QSplitter>

#include "menucontainer.hpp"
#include "toolwindowbar.hpp"
#include "toolwindows/toolwindowview.hpp"

class QAction;
class QMainWindow;
class QMenu;
class QToolButton;

namespace ads
{
    class CDockAreaWidget;
    class CDockAreaTitleBar;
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
     *
     * A Tool Window's View Mode decides how it is placed: docked (Dock
     * Pinned), as an ADS auto-hide overlay from its Anchor's edge (Dock
     * Unpinned; ADS's own side bars stay hidden, the Tool Window Bars take
     * their part), or in an ADS floating window that is parented to the
     * dock manager and so stays above it (Float) or parentless (Window).
     * Floating windows can't be docked by moving them, and closing one is
     * reported as a hide.
     *
     * The title bar shows the client's title actions, the options button
     * and the hide button. The options button and a right-click on the
     * title bar open the same options menu, which is filled each time it
     * opens: the client's entries, a separator, View Mode, Move To,
     * Resize, Remove from Sidebar and Help.
     * Every Tool Window also has a button on the Tool Window Bar of its
     * Anchor, checked while the Tool Window is visible; clicking it reports
     * a toggle to the listener. A Tool Window removed from its bar has no
     * button; the More Tool Windows button ("⋯") on the Left bar lists it
     * with its activate action instead.
     */
    class DockingToolWindowView
        : public QObject
        , public core::ToolWindowView
    {
        Q_OBJECT
    public:
        DockingToolWindowView(QMainWindow& mainWindow,
                              ads::CDockManager& dockManager,
                              ToolWindowBars bars);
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
        void setToolWindowPlace(const HierarchicalId& id,
                                core::ToolWindowPlace place) override;
        void setToolWindowOnBar(const HierarchicalId& id, bool onBar) override;
        void setViewMode(const HierarchicalId& id,
                         ToolWindowViewMode mode) override;
        void showToolWindow(const HierarchicalId& id,
                            core::ToolWindowPlace place) override;
        void hideToolWindow(const HierarchicalId& id) override;
        void focusToolWindow(const HierarchicalId& id) override;
        [[nodiscard]] bool hasFocus(const HierarchicalId& id) const override;
        void addTitleAction(const HierarchicalId& id, QAction* action) override;
        [[nodiscard]] MenuContainerInterface* optionsMenu(
            const HierarchicalId& id) override;
        void enableHelp(const HierarchicalId& id) override;
        void setHideActiveToolWindowAction(QAction* action) override;
        [[nodiscard]] std::optional<int> toolWindowSize(
            const HierarchicalId& id) const override;
        void setToolWindowSize(const HierarchicalId& id,
                               std::optional<int> size) override;
        void setAppearance(
            const core::ToolWindowAppearance& appearance) override;
        void stretchToolWindow(const HierarchicalId& id,
                               core::ToolWindowStretch direction) override;
        void toggleMaximized(const HierarchicalId& id) override;
        void setStretchAction(core::ToolWindowStretch direction,
                              QAction* action) override;

    protected:
        bool eventFilter(QObject* watched, QEvent* event) override;

    private:
        struct Entry
        {
            HierarchicalId id;
            QPointer<ads::CDockWidget> dockWidget;
            QPointer<QAction> activateAction;
            QPointer<QAction> hideAction;
            QPointer<QToolButton> barButton;
            core::ToolWindowPlace barPlace;
            bool onBar{true};
            bool visible{false};
            std::optional<core::ToolWindowPlace> place;
            std::optional<int> pendingSize;
            std::optional<int> lastSize;
            std::vector<QPointer<QAction>> titleActions;
            QPointer<QAction> optionsAction;
            QPointer<QAction> helpAction;
            QPointer<QMenu> viewModeMenu;
            QPointer<QMenu> moveToMenu;
            // Its entries are in the order of core::ToolWindowStretch.
            QPointer<QMenu> resizeMenu;
            QPointer<QAction> removeFromBarAction;
            // The client's part of the options menu.
            std::unique_ptr<MenuContainer> clientMenu;
            bool helpEnabled{false};
            ToolWindowViewMode viewMode{ToolWindowViewMode::DockPinned};
            // How it is placed in ADS while place is set.
            ToolWindowViewMode placedMode{ToolWindowViewMode::DockPinned};
        };

        // A maximized Tool Window: the splitter sizes it had before,
        // innermost splitter first, and its size then.
        struct Maximized
        {
            std::string name;
            std::vector<std::pair<QPointer<QSplitter>, QList<int>>> sizes;
            std::optional<int> size;
        };

        void restoreMaximized(const std::string& name);
        void placeDockWidget(Entry& entry, core::ToolWindowPlace place);
        void detach(Entry& entry);
        void placeUnpinned(Entry& entry, core::ToolWindowPlace place);
        void placeFloating(Entry& entry);
        void showFloatingWindow(const Entry& entry) const;
        void hideAutoHideSideBars() const;
        [[nodiscard]] QList<QAction*> shortcutActions() const;
        [[nodiscard]] const Entry* entryOfFloatingWindow(
            const QObject* window) const;
        void hideUnpinnedLeftBy(QWidget* old, QWidget* now);
        void placeAndWatch(Entry& entry, core::ToolWindowPlace place);
        void placeAllAgain();
        void takeSizeToShow(Entry& entry, core::ToolWindowPlace place);
        static void styleBarButton(QToolButton& button, const QString& title,
                                   bool showName);
        [[nodiscard]] ads::CDockAreaWidget* areaAt(core::ToolWindowPlace place,
                                                   const Entry& except) const;
        static void applyPendingSize(Entry& entry);
        [[nodiscard]] std::optional<HierarchicalId> toolWindowOfHandle(
            const QObject* handle) const;
        [[nodiscard]] static std::optional<int> shownSize(const Entry& entry);
        static void forgetSizeIfTurned(Entry& entry,
                                       core::ToolWindowPlace place);
        void onFocusChanged(QWidget* old, QWidget* now);
        void updateHideToolTip(const Entry& entry) const;
        void createOptionsMenu(Entry& entry);
        void fillOptionsMenu(const std::string& name);
        void fillViewModeMenu(const Entry& entry);
        void fillMoveToMenu(const Entry& entry);
        void createResizeMenu(Entry& entry);
        void fillResizeMenu(const Entry& entry) const;
        static void updateTitleBarActions(const Entry& entry);
        [[nodiscard]] static QString placeName(core::ToolWindowPlace place);
        [[nodiscard]] static QString viewModeName(ToolWindowViewMode mode);
        [[nodiscard]] const Entry* entryForContextMenu(QObject* watched) const;
        bool handleFloatingWindowEvent(QObject* watched, QEvent* event);
        bool showOptionsMenuFor(QObject* watched, const QEvent* event) const;
        void onDockWidgetResized(const QObject* watched);
        void watchTitleBar(const Entry& entry);
        static void updateBarButtonToolTip(const Entry& entry);
        QToolButton* createBarButton(const ToolWindowDescriptor& descriptor);
        void moveBarButton(Entry& entry, core::ToolWindowPlace place) const;
        static void setVisibleState(Entry& entry, bool visible);
        void createMoreButton();
        void fillMoreMenu();

        [[nodiscard]] Entry* entry(const HierarchicalId& id);
        // The Tool Window, if it is placed and visible.
        [[nodiscard]] Entry* shownEntry(const HierarchicalId& id);
        [[nodiscard]] const Entry* entry(const HierarchicalId& id) const;

        QMainWindow& m_mainWindow;
        ads::CDockManager& m_dockManager;
        ToolWindowBars m_bars;
        core::ToolWindowViewListener* m_listener{nullptr};
        std::map<std::string, Entry> m_entries;
        std::unique_ptr<ToolWindowDragController> m_dragController;
        core::ToolWindowAppearance m_appearance;
        // The last size of each of the six places, shared by its Tool
        // Windows unless each keeps its own.
        static constexpr std::size_t PLACE_COUNT{6};
        std::array<std::optional<int>, PLACE_COUNT> m_splitSizes;
        std::optional<Maximized> m_maximized;
        // The Window menu's Resize commands, in the order of
        // core::ToolWindowStretch; their shortcuts are in the options menus.
        static constexpr std::size_t STRETCH_COUNT{4};
        std::array<QPointer<QAction>, STRETCH_COUNT> m_stretchActions;
        QPointer<QMenu> m_moreMenu;
        // Set while the view itself moves the focus or re-places a Tool
        // Window, so a Dock Unpinned one doesn't hide itself.
        bool m_movingFocus{false};
        // Its shortcut is in every hide button's tooltip.
        QPointer<QAction> m_hideActiveAction;
    };
} // namespace aide::gui

#endif // AIDE_DOCKING_TOOL_WINDOW_VIEW_HPP
