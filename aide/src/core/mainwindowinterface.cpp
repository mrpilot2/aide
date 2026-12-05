#include <aide/mainwindowinterface.hpp>

using aide::core::MainWindowInterface;

MainWindowInterface::MainWindowInterface(QWidget* parent)
    : QMainWindow(parent)
{}

MainWindowInterface::~MainWindowInterface() = default;

void MainWindowInterface::setCentralWidget(QWidget* widget)
{
    setCentralContent(widget);
}

QWidget* MainWindowInterface::centralWidget() const
{
    return centralContent();
}

QWidget* MainWindowInterface::takeCentralWidget()
{
    return takeCentralContent();
}

void MainWindowInterface::setCentralContent(QWidget* widget)
{
    QMainWindow::setCentralWidget(widget);
}

QWidget* MainWindowInterface::centralContent() const
{
    return QMainWindow::centralWidget();
}

QWidget* MainWindowInterface::takeCentralContent()
{
    return QMainWindow::takeCentralWidget();
}
