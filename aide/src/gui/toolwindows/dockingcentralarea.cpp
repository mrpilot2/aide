#include "dockingcentralarea.hpp"

#include <DockManager.h>
#include <DockWidget.h>

#include <QGridLayout>
#include <QMainWindow>
#include <QPalette>
#include <QVBoxLayout>
#include <QWidget>

#include "dockingtoolwindowview.hpp"

using aide::gui::DockingCentralArea;
using aide::gui::ToolWindowBar;

namespace
{
    // The main window's central widget: the dock manager with the Tool
    // Window Bars around it.
    QWidget* createFrame(QMainWindow& mainWindow)
    {
        auto* frame = new QWidget(&mainWindow);
        frame->setObjectName("aide_toolWindowFrame");
        mainWindow.QMainWindow::setCentralWidget(frame);
        return frame;
    }

    ads::CDockManager* createDockManager(QWidget& frame)
    {
        // ADS configuration is process-wide and must be set before a dock
        // manager is created; set it every time, not once per process.
        // Tool Window title bars carry only aIDE's own buttons: no ADS
        // close, undock or tabs menu buttons, and no undocking by
        // double-click.
        ads::CDockManager::ConfigFlags flags{
            ads::CDockManager::DefaultOpaqueConfig};
        flags &= ~ads::CDockManager::ConfigFlags{
            ads::CDockManager::DefaultDockAreaButtons |
            ads::CDockManager::ActiveTabHasCloseButton |
            ads::CDockManager::DoubleClickUndocksWidget};
        // Floating Tool Windows (Float and Window View Modes) are moved by
        // their native title bar, never by ADS's own one.
        flags |= ads::CDockManager::FloatingContainerForceNativeTitleBar;
        // ADS gives every auto-hide overlay its pin button, which would dock
        // the Tool Window behind the Tool Window Manager's back. Tool Window
        // dock widgets are not pinnable, so ADS disables that button; this
        // hides it. (CTitleBarButton::setShowInTitleBar is not exported from
        // the ADS DLL, so a Windows shared ADS cannot link against it.)
        flags |= ads::CDockManager::DockAreaHideDisabledButtons;
        ads::CDockManager::setConfigFlags(flags);
        // Dock Unpinned Tool Windows are ADS auto-hide overlays, opened and
        // closed only by aIDE: no ADS buttons, no closing on outside clicks.
        ads::CDockManager::setAutoHideConfigFlags(
            {ads::CDockManager::AutoHideFeatureEnabled});

        auto* dockManager = new ads::CDockManager(&frame);
        dockManager->setObjectName("aide_dockManager");
        return dockManager;
    }

    // Creates the dock manager's central dock widget with a host widget for
    // the client's content and returns that host.
    QWidget* createContentHost(ads::CDockManager& dockManager)
    {
        auto* centralDockWidget =
            new ads::CDockWidget(&dockManager, QString{}, &dockManager);
        centralDockWidget->setObjectName("aide_centralArea");

        auto* host = new QWidget(centralDockWidget);
        // ADS's stylesheet paints dock widgets in palette(light); keep the
        // window background the central widget had without Tool Windows.
        host->setBackgroundRole(QPalette::Window);
        host->setAutoFillBackground(true);
        centralDockWidget->setWidget(host, ads::CDockWidget::ForceNoScrollArea);
        dockManager.setCentralWidget(centralDockWidget);
        return host;
    }
} // namespace

// The CDockManager constructor makes itself the main window's central widget,
// deleting the previous one, so take that first and keep it as the content.
DockingCentralArea::DockingCentralArea(QMainWindow& mainWindow)
    : DockingCentralArea(mainWindow,
                         mainWindow.QMainWindow::takeCentralWidget())
{}

DockingCentralArea::DockingCentralArea(QMainWindow& mainWindow,
                                       QWidget* initialContent)
    : m_frame{createFrame(mainWindow)}
    , m_dockManager{createDockManager(*m_frame)}
    , m_bars{.left   = new ToolWindowBar(ToolWindowAnchor::Left, m_frame),
             .right  = new ToolWindowBar(ToolWindowAnchor::Right, m_frame),
             .bottom = new ToolWindowBar(ToolWindowAnchor::Bottom, m_frame)}
    , m_host{createContentHost(*m_dockManager)}
    , m_hostLayout{new QVBoxLayout(m_host)}
    , m_toolWindowView{std::make_unique<DockingToolWindowView>(
          mainWindow, *m_dockManager, m_bars)}
{
    // The bottom bar runs below the side bars, along the full width.
    auto* frameLayout = new QGridLayout(m_frame);
    frameLayout->setContentsMargins(0, 0, 0, 0);
    frameLayout->setSpacing(0);
    frameLayout->addWidget(m_bars.left, 0, 0);
    frameLayout->addWidget(m_dockManager, 0, 1);
    frameLayout->addWidget(m_bars.right, 0, 2);
    frameLayout->addWidget(m_bars.bottom, 1, 0, 1, 3);
    frameLayout->setColumnStretch(1, 1);
    frameLayout->setRowStretch(0, 1);

    m_hostLayout->setContentsMargins(0, 0, 0, 0);
    m_hostLayout->setSpacing(0);
    replaceContent(initialContent);
}

DockingCentralArea::~DockingCentralArea() = default;

QWidget* DockingCentralArea::content() const
{
    return m_content;
}

void DockingCentralArea::setContent(QWidget* widget)
{
    replaceContent(widget);
}

void DockingCentralArea::replaceContent(QWidget* widget)
{
    if (widget == m_content) { return; }

    // Same as QMainWindow::setCentralWidget(): the old content goes away.
    if (m_content != nullptr) {
        m_content->hide();
        m_content->deleteLater();
    }

    m_content = widget;
    if (widget != nullptr) { m_hostLayout->addWidget(widget); }
}

aide::core::ToolWindowView* DockingCentralArea::toolWindowView() const
{
    return m_toolWindowView.get();
}

QWidget* DockingCentralArea::takeContent()
{
    QWidget* widget = m_content;
    if (widget != nullptr) {
        m_hostLayout->removeWidget(widget);
        widget->setParent(nullptr);
    }
    m_content = nullptr;
    return widget;
}
