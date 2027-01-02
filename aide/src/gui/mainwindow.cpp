
#include "mainwindow.hpp"

#include <algorithm>
#include <utility>
#include <vector>

#include <QCheckBox>
#include <QEvent>
#include <QFrame>
#include <QKeySequence>
#include <QLayout>
#include <QList>
#include <QMenu>
#include <QMessageBox>
#include <QMoveEvent>
#include <QObject>
#include <QPushButton>
#include <QResizeEvent>
#include <QString>
#include <QVBoxLayout>
#include <QWidget>

#include <aide/aideconstants.hpp>
#include <aide/gui/widgets/banner.hpp>
#include <aide/gui/widgets/notificationview.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/menucontainerinterface.hpp>

#include "actions/actionregistry.hpp"
#include "applicationtranslator.hpp"
#include "centralarea.hpp"
#include "help/showhelpusecase.hpp"
#include "mainwindowcontroller.hpp"
#include "platform/osfilemanagerlauncher.hpp"
#include "settings/settingsdialog.hpp"
#include "ui_mainwindow.h"

using aide::HierarchicalId;
using aide::NotificationType;
using aide::constants::CONSTANTS;
using aide::core::UserSelection;
using aide::gui::MainWindow;
using aide::gui::MainWindowControllerPtr;
using aide::gui::TranslatorInterface;
using aide::widgets::Banner;
using aide::widgets::NotificationView;

extern int qInitResources_icons();

MainWindow::MainWindow(LoggerPtr loggerInterface, ApplicationConfig config,
                       QWidget* parent)
    : MainWindowInterface(parent)
    , logger{std::move(loggerInterface)}
    , m_config{std::move(config)}
    , m_translator{std::make_shared<ApplicationTranslator>(logger)}
    , m_ui(new Ui::MainWindow)
{
    qInitResources_icons();

    m_ui->setupUi(this);

    m_centralArea = createCentralArea(
        *this, m_config.isEnabled(ApplicationConfig::Feature::ToolWindows));
}

MainWindow::~MainWindow() = default;

void MainWindow::setMainWindowController(
    MainWindowControllerPtr controller,
    const ActionRegistryInterfacePtr& actionRegistry)
{
    m_controller = std::move(controller);
    registerActions(actionRegistry);
}

void MainWindow::restoreGeometryAndState(const QByteArray geometry,
                                         const QByteArray state)
{
    this->restoreGeometry(geometry);
    this->restoreState(state);
}

void MainWindow::registerActions(
    const ActionRegistryInterfacePtr& actionRegistry)
{
    const auto* menuFileContainer{
        actionRegistry->createMenu(CONSTANTS().MENU_FILE, m_ui->menubar)};
    auto* menuFile{menuFileContainer->menu()};
    menuFile->setTitle(QApplication::tr("&File", "MainWindow"));

    m_actionSettings = new QAction(tr("Settings"), this);
    connect(m_actionSettings, &QAction::triggered, m_controller.get(),
            &MainWindowController::onUserWantsToShowSettingsDialog);
    menuFile->addAction(m_actionSettings);

    actionRegistry->registerAction(
        m_actionSettings, CONSTANTS().FILE_SETTINGS,
        tr("Edit application settings").toStdString(),
        {QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_S)});
    menuFile->addSeparator();

    m_actionQuit =
        new QAction(createIconFromTheme("application-exit"), tr("Quit"), this);
    connect(m_actionQuit, &QAction::triggered, this,
            &MainWindow::quitApplication);
    menuFile->addAction(m_actionQuit);

    actionRegistry->registerAction(
        m_actionQuit, CONSTANTS().FILE_QUIT,
        tr("Quits the application").toStdString(),
        {QKeySequence(QKeySequence::Quit), QKeySequence("Alt+F4")});

    m_ui->menubar->addMenu(menuFile);

    registerViewMenu(actionRegistry);
    registerWindowMenu(actionRegistry);

    const auto* menuHelpContainer{
        actionRegistry->createMenu(CONSTANTS().MENU_HELP, m_ui->menubar)};
    auto* menuHelp{menuHelpContainer->menu()};
    menuHelp->setTitle(QApplication::tr("&Help", "MainWindow"));

    // Gating: not created, not registered, mirroring registerGatedHelpActions
    // below - but gated on help rather than on a Feature value of its own:
    // Help Contents needs the client's Help Base URL, while Context Help also
    // opens the topics of plugins with their own help site.
    if (core::ShowHelpUseCase::hasHelpContents(m_config)) {
        registerHelpContentsAction(menuHelp, actionRegistry);
    }
    if (core::ShowHelpUseCase::isHelpActive(m_config)) {
        registerContextHelpAction(actionRegistry);
    }
    registerGatedHelpActions(menuHelp, actionRegistry);

    m_actionAboutAide = new QAction(tr("About") + " aIDE", this);
    connect(m_actionAboutAide, &QAction::triggered, m_controller.get(),
            &MainWindowController::onUserWantsToShowAboutAideDialog);
    menuHelp->addAction(m_actionAboutAide);
    actionRegistry->registerAction(m_actionAboutAide,
                                   CONSTANTS().HELP_ABOUT_AIDE);

    m_actionAboutQt = new QAction(tr("About Qt"), this);
    connect(m_actionAboutQt, &QAction::triggered, QApplication::instance(),
            &QApplication::aboutQt);
    menuHelp->addAction(m_actionAboutQt);

    actionRegistry->registerAction(m_actionAboutQt, CONSTANTS().HELP_ABOUT_QT);
    m_ui->menubar->addMenu(menuHelp);
}

void MainWindow::registerViewMenu(
    const ActionRegistryInterfacePtr& actionRegistry)
{
    // Gating: not created, not registered. When the feature is disabled the
    // action is neither built nor registered, and the View menu - which would
    // otherwise be empty - is not created either, so it leaves no trace in the
    // menu bar or the key-binding editor.
    if (!m_config.isEnabled(ApplicationConfig::Feature::ViewFullscreenAction)) {
        return;
    }

    const auto* menuViewContainer{
        actionRegistry->createMenu(CONSTANTS().MENU_VIEW, m_ui->menubar)};
    auto* menuView{menuViewContainer->menu()};
    menuView->setTitle(QApplication::tr("&View", "MainWindow"));

    m_actionFullScreen = new QAction(tr("Full Screen"), this);
    m_actionFullScreen->setCheckable(true);
    m_actionFullScreen->setChecked(
        windowState().testFlag(Qt::WindowFullScreen));
    connect(m_actionFullScreen, &QAction::triggered, this,
            &MainWindow::toggleFullScreen);
    menuView->addAction(m_actionFullScreen);

    actionRegistry->registerAction(m_actionFullScreen,
                                   CONSTANTS().VIEW_FULLSCREEN,
                                   tr("Toggle full screen mode").toStdString(),
                                   {QKeySequence(Qt::Key_F11)});

    m_ui->menubar->addMenu(menuView);
}

void MainWindow::registerWindowMenu(
    const ActionRegistryInterfacePtr& actionRegistry)
{
    // Only with Tool Windows on. The main window adds the menu and its
    // submenus to the menu bar; core::ToolWindowCommands fills them.
    if (toolWindowView() == nullptr) { return; }

    auto* menuWindow{
        actionRegistry->createMenu(CONSTANTS().MENU_WINDOW, m_ui->menubar)
            ->menu()};
    menuWindow->setTitle(QApplication::tr("&Window", "MainWindow"));

    // core::ToolWindowLayoutCommands fills it.
    auto* layouts{
        actionRegistry->createMenu(CONSTANTS().WINDOW_LAYOUTS, menuWindow)
            ->menu()};
    layouts->setTitle(tr("Layouts"));
    menuWindow->addMenu(layouts);

    auto* activeToolWindow{
        actionRegistry
            ->createMenu(CONSTANTS().WINDOW_ACTIVE_TOOL_WINDOW, menuWindow)
            ->menu()};
    activeToolWindow->setTitle(tr("Active Tool Window"));
    menuWindow->addMenu(activeToolWindow);

    auto* toolWindows{
        actionRegistry->createMenu(CONSTANTS().WINDOW_TOOL_WINDOWS, menuWindow)
            ->menu()};
    toolWindows->setTitle(tr("Tool Windows"));
    menuWindow->addMenu(toolWindows);

    m_ui->menubar->addMenu(menuWindow);
}

void MainWindow::registerHelpContentsAction(
    QMenu* menuHelp, const ActionRegistryInterfacePtr& actionRegistry)
{
    // Only called while Help Contents can open. It heads the Help menu and is
    // followed by a separator; no default shortcut, so it can only be bound
    // by the user in the Keymap.
    m_actionHelpContents = new QAction(tr("Help Contents"), this);
    connect(m_actionHelpContents, &QAction::triggered, m_controller.get(),
            &MainWindowController::onUserWantsToShowHelpContents);
    menuHelp->addAction(m_actionHelpContents);
    actionRegistry->registerAction(
        m_actionHelpContents, CONSTANTS().HELP_CONTENTS,
        tr("Open the help contents in the browser").toStdString());
    menuHelp->addSeparator();
}

void MainWindow::registerContextHelpAction(
    const ActionRegistryInterfacePtr& actionRegistry)
{
    // Only called while help is active. Context Help is not shown in the
    // Help menu: it is added to the main window only, so its shortcut works
    // there and it can be remapped in the Keymap.

    // Every platform binding of Help Contents, not just the first.
    const auto bindings = QKeySequence::keyBindings(QKeySequence::HelpContents);
    const std::vector<QKeySequence> defaultKeySequences(bindings.begin(),
                                                        bindings.end());

    m_actionContextHelp = new QAction(tr("Context Help"), this);
    connect(m_actionContextHelp, &QAction::triggered, m_controller.get(),
            &MainWindowController::onUserWantsToShowContextHelp);
    addAction(m_actionContextHelp);
    actionRegistry->registerAction(
        m_actionContextHelp, CONSTANTS().HELP_CONTEXT_HELP,
        tr("Open help for the focused widget in the browser").toStdString(),
        defaultKeySequences);
}

void MainWindow::registerGatedHelpActions(
    QMenu* menuHelp, const ActionRegistryInterfacePtr& actionRegistry)
{
    // Gating: not created, not registered, mirroring registerViewMenu above.
    // These features default to disabled since they are only appropriate
    // for developer-facing consumer applications. Both gated actions share
    // one trailing separator, added only if at least one of them was
    // actually registered, so the Help menu never shows a stray separator
    // before "About Aide" / "About Qt".
    bool anyGatedActionRegistered = false;

    if (m_config.isEnabled(
            ApplicationConfig::Feature::ShowLogInFileManagerAction)) {
        const core::OsFileManagerLauncher launcher;
        m_actionShowLogInFileManager = new QAction(
            tr("Show Log in %1")
                .arg(QString::fromStdString(launcher.displayName())),
            this);
        connect(m_actionShowLogInFileManager, &QAction::triggered,
                m_controller.get(),
                &MainWindowController::onUserWantsToShowLogInFileManager);
        menuHelp->addAction(m_actionShowLogInFileManager);
        actionRegistry->registerAction(
            m_actionShowLogInFileManager,
            CONSTANTS().HELP_SHOW_LOG_IN_FILE_MANAGER);
        anyGatedActionRegistered = true;
    }

    if (m_config.isEnabled(ApplicationConfig::Feature::ReportBugAction)) {
        m_actionReportBug = new QAction(tr("Report Bug in aIDE"), this);
        connect(m_actionReportBug, &QAction::triggered, m_controller.get(),
                &MainWindowController::onUserWantsToReportBug);
        menuHelp->addAction(m_actionReportBug);
        actionRegistry->registerAction(m_actionReportBug,
                                       CONSTANTS().HELP_REPORT_BUG);
        anyGatedActionRegistered = true;
    }

    if (anyGatedActionRegistered) { menuHelp->addSeparator(); }
}

void MainWindow::toggleFullScreen()
{
    // Toggle only the full-screen flag so the underlying maximized/normal
    // state is preserved: leaving full screen returns the window to whatever
    // it was before, in particular a maximized window stays maximized.
    // QWidget::showFullScreen() would instead clear the maximized flag, so it
    // is deliberately not used here.
    setWindowState(windowState() ^ Qt::WindowFullScreen);
}

void MainWindow::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::WindowStateChange &&
        m_actionFullScreen != nullptr) {
        // Drive the checkmark from the real window state so it stays truthful
        // whether the change came from F11, from geometry restore on launch,
        // or from the window manager.
        m_actionFullScreen->setChecked(
            windowState().testFlag(Qt::WindowFullScreen));
    }
    if (event->type() == QEvent::WindowStateChange) {
        m_geometrySave.request();
    }
    MainWindowInterface::changeEvent(event);
}

void MainWindow::moveEvent(QMoveEvent* event)
{
    m_geometrySave.request();
    MainWindowInterface::moveEvent(event);
}

void MainWindow::resizeEvent(QResizeEvent* event)
{
    m_geometrySave.request();
    MainWindowInterface::resizeEvent(event);
}

void MainWindow::saveGeometryAndState() const
{
    if (m_controller != nullptr) {
        m_controller->onMainWindowGeometryChanged(saveGeometry(), saveState());
    }
}

std::shared_ptr<TranslatorInterface> MainWindow::translator() const
{
    return m_translator;
}

void MainWindow::refreshIcons()
{
    if (m_actionQuit != nullptr) {
        m_actionQuit->setIcon(createIconFromTheme("application-exit"));
    }
}

QIcon MainWindow::createIconFromTheme(const std::string& iconName)
{
    QIcon icon;
    if (const QString iconThemeName = QString::fromStdString(iconName);
        QIcon::hasThemeIcon(iconThemeName)) {
        icon = QIcon::fromTheme(iconThemeName);
    } else {
        icon.addFile(QString::fromUtf8(""), QSize(), QIcon::Normal, QIcon::Off);
    }
    return icon;
}

Banner* MainWindow::addBanner(NotificationType type, const QString& message)
{
    ensureBannerHost();

    auto* banner = new Banner(type, message, m_bannerHost);
    connect(banner, &Banner::closed, this,
            [this, banner]() { removeBanner(banner); });

    m_banners.push_back(banner);
    rebuildBannerHostLayout();

    return banner;
}

void MainWindow::removeBanner(Banner* banner)
{
    const auto it = std::ranges::find(m_banners, banner);
    if (it == m_banners.end()) { return; }

    m_banners.erase(it);
    // Detach immediately rather than waiting for the deferred deletion to
    // run, so the banner is no longer reachable (e.g. via findChildren())
    // as soon as removeBanner() returns.
    banner->setParent(nullptr);
    banner->deleteLater();
    rebuildBannerHostLayout();
}

void MainWindow::createNotificationLogView(
    aide::NotificationManagerInterface& manager,
    aide::SettingsInterface& settings)
{
    m_notificationLogView = new NotificationView(manager, settings, this);
    // Not added to any layout by aIDE (see class comment on
    // notificationLogView()): stays hidden until a consumer embeds it and
    // shows it. Without this, Qt auto-shows this raw child as soon as the
    // main window is shown, painting it at (0,0) on top of the menu bar for
    // any consumer that never places it.
    m_notificationLogView->hide();

    connect(m_notificationLogView, &NotificationView::settingsRequested,
            m_controller.get(),
            &MainWindowController::onUserWantsToShowNotificationSettings);
    connect(m_notificationLogView, &NotificationView::groupSettingsRequested,
            m_controller.get(), [this](const HierarchicalId&) {
                m_controller->onUserWantsToShowNotificationSettings();
            });
}

aide::widgets::NotificationView* MainWindow::notificationLogView() const
{
    return m_notificationLogView;
}

aide::core::ToolWindowView* MainWindow::toolWindowView() const
{
    return m_centralArea->toolWindowView();
}

void MainWindow::setCentralContent(QWidget* widget)
{
    if (m_bannerWrapper.isNull()) {
        m_centralArea->setContent(widget);
        return;
    }
    // Below the Banners, which stay, with QMainWindow's semantics otherwise.
    if (widget == m_wrappedContent) { return; }
    delete m_wrappedContent.data();
    m_wrappedContent = widget;
    if (widget != nullptr) { m_bannerWrapperLayout->addWidget(widget, 1); }
}

QWidget* MainWindow::centralContent() const
{
    if (m_bannerWrapper.isNull()) { return m_centralArea->content(); }
    return m_wrappedContent;
}

QWidget* MainWindow::takeCentralContent()
{
    if (m_bannerWrapper.isNull()) { return m_centralArea->takeContent(); }
    QWidget* widget = m_wrappedContent;
    m_wrappedContent.clear();
    if (widget != nullptr) {
        m_bannerWrapperLayout->removeWidget(widget);
        widget->setParent(nullptr);
    }
    return widget;
}

void MainWindow::ensureBannerHost()
{
    // The banner host wraps whatever is currently the central widget the
    // first time a banner is requested, so it works whether the consumer
    // set a central widget before or never at all. From then on, a new
    // central widget replaces only the wrapped one (setCentralContent()), so
    // the banners stay.
    if (!m_bannerWrapper.isNull()) { return; }

    auto* previousCentralWidget = m_centralArea->takeContent();

    m_bannerWrapper       = new QWidget(this);
    auto* wrapperLayout   = new QVBoxLayout(m_bannerWrapper);
    m_bannerWrapperLayout = wrapperLayout;
    wrapperLayout->setContentsMargins(0, 0, 0, 0);
    wrapperLayout->setSpacing(0);

    m_bannerHost       = new QWidget(m_bannerWrapper);
    m_bannerHostLayout = new QVBoxLayout(m_bannerHost);
    m_bannerHostLayout->setContentsMargins(0, 0, 0, 0);
    m_bannerHostLayout->setSpacing(0);

    wrapperLayout->addWidget(m_bannerHost);
    m_wrappedContent = previousCentralWidget;
    if (previousCentralWidget != nullptr) {
        wrapperLayout->addWidget(previousCentralWidget, 1);
    }

    m_centralArea->setContent(m_bannerWrapper);
}

void MainWindow::rebuildBannerHostLayout()
{
    while (const QLayoutItem* item = m_bannerHostLayout->takeAt(0)) {
        auto* widget = item->widget();
        delete item;
        const bool isBanner =
            std::ranges::find(m_banners, widget) != m_banners.cend();
        if (widget != nullptr && !isBanner) { widget->deleteLater(); }
    }

    for (std::size_t i = 0; i < m_banners.size(); ++i) {
        if (i > 0) {
            auto* divider = new QFrame(m_bannerHost);
            divider->setFrameShape(QFrame::HLine);
            divider->setFrameShadow(QFrame::Plain);
            m_bannerHostLayout->addWidget(divider);
        }
        m_bannerHostLayout->addWidget(m_banners[i]);
    }
}

void MainWindow::quitApplication()
{
    // Not QApplication::quit(): it skips the main window, and so the Close
    // Checks and the exit confirmation, while that is hidden. It may also close
    // other windows before the main window refuses, and it asks floating Tool
    // Windows, which take closing as the user hiding them.
    const bool wasVisible = isVisible();
    if (!close()) { return; }

    QList<QPointer<QWidget>> others;
    for (auto* widget : QApplication::topLevelWidgets()) {
        if (widget != this) { others.append(widget); }
    }
    for (const auto& other : std::as_const(others)) {
        // The windows that keep the application running after the main window
        // was closed.
        if (other == nullptr || !other->isVisible() ||
            !other->testAttribute(Qt::WA_QuitOnClose)) {
            continue;
        }
        if (!other->close()) {
            if (wasVisible) { show(); }
            return;
        }
    }
    QApplication::exit();
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    logger->trace("User requested to close application");
    m_controller->onUserWantsToQuitApplication(event, this->saveGeometry(),
                                               this->saveState());
}
std::tuple<UserSelection, bool> MainWindow::letUserConfirmApplicationClose()
{
    logger->debug("Asking user for confirmation to close application");
    const auto messageBox = std::make_unique<QMessageBox>(this);

    const auto checkBox =
        std::make_unique<QCheckBox>(tr("Don't ask again"), messageBox.get());

    messageBox->setWindowTitle(tr("Confirm exit"));
    messageBox->setText(tr("Are you sure you want to exit?"));
    messageBox->setStandardButtons(QMessageBox::Yes | QMessageBox::No);
    messageBox->setDefaultButton(QMessageBox::Yes);
    messageBox->setIcon(QMessageBox::Question);

    if (auto* layout = dynamic_cast<QGridLayout*>(messageBox->layout());
        layout != nullptr) {
        layout->addWidget(checkBox.get(), 2, 0);
    }
    const auto reply = messageBox->exec();

    logger->debug("User requested to{} ask for exit confirmation again",
                  checkBox->isChecked() ? " do not" : "");

    return std::make_tuple(
        reply == QMessageBox::Yes ? UserSelection::Exit : UserSelection::Cancel,
        checkBox->isChecked());
}
