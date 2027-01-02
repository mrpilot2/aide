#include "plugincentralwidget.hpp"

#include <utility>

#include "contributiongate.hpp"

using aide::core::PluginCentralWidget;

PluginCentralWidget::PluginCentralWidget(
    const ContributionGate& gate, QPointer<MainWindowInterface> mainWindow,
    bool allowed)
    : m_gate{gate}
    , m_mainWindow{std::move(mainWindow)}
    , m_allowed{allowed}
{}

bool PluginCentralWidget::set(QWidget* widget)
{
    if (!m_gate.canContribute()) { return false; }
    if (!m_allowed) {
        m_gate.refuse(
            "only the plugin named with "
            "ApplicationConfig::setCentralWidgetPlugin() can set the central "
            "widget");
        return false;
    }
    if (m_mainWindow.isNull()) {
        m_gate.refuse("the application has no main window");
        return false;
    }
    if (widget == nullptr) {
        remove();
        return true;
    }
    if (widget == m_widget) { return true; }

    // Deleted right away, not later as QMainWindow does, so that none of
    // the Plugin's code runs after it asked for it, or after it stopped.
    std::unique_ptr<QWidget> previous{nullptr};
    if (isShown()) {
        previous.reset(m_mainWindow->takeCentralWidget());
    } else {
        // The client's, also one it set after the Plugin's.
        m_clientWidget.reset(m_mainWindow->takeCentralWidget());
    }
    m_mainWindow->setCentralWidget(widget);
    m_widget = widget;
    return true;
}

void PluginCentralWidget::remove()
{
    if (isShown()) {
        // Deleted right away, see set().
        std::unique_ptr<QWidget> widget{m_mainWindow->takeCentralWidget()};
        m_mainWindow->setCentralWidget(m_clientWidget.release());
        widget.reset();
    } else {
        // The client replaced the Plugin's: this one is out of date.
        m_clientWidget.reset();
    }
    m_widget.clear();
}

bool PluginCentralWidget::isShown() const
{
    return !m_mainWindow.isNull() && !m_widget.isNull() &&
           m_mainWindow->centralWidget() == m_widget;
}
