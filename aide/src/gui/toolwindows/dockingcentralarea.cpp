#include "dockingcentralarea.hpp"

#include <DockManager.h>
#include <DockWidget.h>

#include <QMainWindow>
#include <QPalette>
#include <QVBoxLayout>
#include <QWidget>

#include "dockingtoolwindowview.hpp"

using aide::gui::DockingCentralArea;

namespace
{
    ads::CDockManager* createDockManager(QMainWindow& mainWindow)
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
        ads::CDockManager::setConfigFlags(flags);
        ads::CDockManager::setAutoHideConfigFlags({});

        auto* dockManager = new ads::CDockManager(&mainWindow);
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
    : m_dockManager{createDockManager(mainWindow)}
    , m_host{createContentHost(*m_dockManager)}
    , m_hostLayout{new QVBoxLayout(m_host)}
    , m_toolWindowView{
          std::make_unique<DockingToolWindowView>(mainWindow, *m_dockManager)}
{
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
