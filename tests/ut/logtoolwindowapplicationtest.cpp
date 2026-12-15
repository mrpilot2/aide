#include <algorithm>
#include <array>
#include <functional>
#include <memory>
#include <string>

#include <catch2/catch_test_macros.hpp>

#include <QAbstractButton>
#include <QAbstractItemModel>
#include <QAbstractSlider>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QKeySequence>
#include <QLineEdit>
#include <QList>
#include <QMenu>
#include <QPalette>
#include <QPointer>
#include <QScrollBar>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QTimer>
#include <QToolButton>
#include <QTreeView>
#include <QUrl>

#include <aide/actionregistryinterface.hpp>
#include <aide/aideconstants.hpp>
#include <aide/application.hpp>
#include <aide/applicationconfig.hpp>
#include <aide/builtintoolwindows.hpp>
#include <aide/helptopicid.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/toolwindowdescriptor.hpp>
#include <aide/toolwindowmanagerinterface.hpp>

#include "mockurllauncher.hpp"

using aide::BuiltInToolWindowOptions;
using aide::HelpTopicId;
using aide::HierarchicalId;
using aide::ToolWindowAnchor;
using aide::ToolWindowSplit;
using aide::constants::CONSTANTS;
using Feature = aide::ApplicationConfig::Feature;

namespace
{
    // An Application with Tool Windows on and help active through a mock
    // launcher.
    struct LogApplication
    {
        static aide::ApplicationConfig prepare(
            const std::shared_ptr<aide::test::MockUrlLauncher>& launcher,
            bool toolWindows)
        {
            aide::Application::disableLoggingToConsole();
            aide::Application::setApplicationName("aide_test");
            aide::Application::setOrganizationName("aide_company");
            return aide::ApplicationConfig{}
                .setEnabled(Feature::ToolWindows, toolWindows)
                .setUrlLauncher(launcher)
                .setHelpBaseUrl(QUrl("https://x/help"));
        }

        explicit LogApplication(bool toolWindows = true)
            : app{numberOfArgs, appName.data(), prepare(launcher, toolWindows)}
        {
            app.mainWindow()->setCentralWidget(central);
        }

        [[nodiscard]] aide::ToolWindowManagerInterface& manager() const
        {
            return app.toolWindowManager();
        }

        [[nodiscard]] aide::core::MainWindowInterface& mainWindow() const
        {
            return *app.mainWindow();
        }

        void showMainWindow() const
        {
            mainWindow().show();
            mainWindow().activateWindow();
            REQUIRE(QTest::qWaitForWindowActive(&mainWindow()));
        }

        std::shared_ptr<aide::test::MockUrlLauncher> launcher{
            std::make_shared<aide::test::MockUrlLauncher>()};
        int numberOfArgs{1};
        // NOLINTNEXTLINE
        std::array<char*, 1> appName{{const_cast<char*>("aide_test")}};
        aide::Application app;
        QLineEdit* central{new QLineEdit("central content")};
    };

    QTreeView* recordsView(const QWidget& window)
    {
        return window.findChild<QTreeView*>("aide_logRecords");
    }

    // The messages of the rows the Log Tool Window shows, top to bottom.
    QStringList shownMessages(const QWidget& window)
    {
        QStringList messages;
        const auto* view = recordsView(window);
        if (view == nullptr) { return messages; }
        const auto* model = view->model();
        const int messageColumn{model->columnCount() - 1};
        for (int row = 0; row < model->rowCount(); ++row) {
            messages << model->index(row, messageColumn).data().toString();
        }
        return messages;
    }

    // The level cell of the row showing @p message, or an invalid index.
    QModelIndex levelCell(const QWidget& window, const QString& message)
    {
        const auto* view = recordsView(window);
        if (view == nullptr) { return {}; }
        const auto* model = view->model();
        const int messageColumn{model->columnCount() - 1};
        for (int row = 0; row < model->rowCount(); ++row) {
            if (model->index(row, messageColumn).data().toString() == message) {
                return model->index(row, 1);
            }
        }
        return {};
    }

    QColor foreground(const QModelIndex& index)
    {
        return index.data(Qt::ForegroundRole).value<QColor>();
    }

    const HierarchicalId& logId()
    {
        return aide::logToolWindowId();
    }

    // Opens the Log, logs one record per level from Info up and waits until
    // the last one shows.
    void showOneRecordPerLevel(const auto& fixture)
    {
        fixture.app.enableLogToolWindow();
        fixture.showMainWindow();
        fixture.manager().show(logId());
        aide::Application::logger()->info("colored info");
        aide::Application::logger()->warn("colored warning");
        aide::Application::logger()->error("colored error");
        aide::Application::logger()->critical("colored critical");
        REQUIRE(QTest::qWaitFor([&] {
            return shownMessages(fixture.mainWindow())
                .contains("colored critical");
        }));
    }
} // namespace

TEST_CASE("The Log Tool Window exists only after the client enables it",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const LogApplication fixture;
    const bool registeredBefore = fixture.manager().isRegistered(logId());

    REQUIRE(fixture.app.enableLogToolWindow());

    REQUIRE_FALSE(registeredBefore);
    REQUIRE(fixture.manager().isRegistered(logId()));
    REQUIRE(fixture.manager().anchor(logId()) == ToolWindowAnchor::Bottom);
    REQUIRE(fixture.manager().split(logId()) == ToolWindowSplit::Primary);
    REQUIRE_FALSE(fixture.manager().isVisible(logId()));
}

TEST_CASE("The Log Tool Window shows records logged before it was opened",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const LogApplication fixture;
    fixture.app.enableLogToolWindow();
    aide::Application::logger()->info("logged before the Log was opened");

    fixture.showMainWindow();
    fixture.manager().show(logId());

    REQUIRE(shownMessages(fixture.mainWindow())
                .contains("logged before the Log was opened"));
}

TEST_CASE("The Log Tool Window appends records as they are logged",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const LogApplication fixture;
    fixture.app.enableLogToolWindow();
    fixture.showMainWindow();
    fixture.manager().show(logId());

    aide::Application::logger()->warn("logged while the Log is open");

    REQUIRE(QTest::qWaitFor([&] {
        return shownMessages(fixture.mainWindow())
            .contains("logged while the Log is open");
    }));
}

TEST_CASE("The Log Tool Window shows a record logged as it opens only once",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const LogApplication fixture;
    fixture.app.enableLogToolWindow();
    fixture.showMainWindow();

    // Its queued delivery is still pending when the Log reads the buffer.
    aide::Application::logger()->info("logged just before the Log opened");
    fixture.manager().show(logId());
    aide::Application::logger()->info("logged after the Log opened");
    REQUIRE(QTest::qWaitFor([&] {
        return shownMessages(fixture.mainWindow())
            .contains("logged after the Log opened");
    }));

    REQUIRE(shownMessages(fixture.mainWindow())
                .count("logged just before the Log opened") == 1);
}

TEST_CASE("The Log Tool Window's level filter hides less important records",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const LogApplication fixture;
    fixture.app.enableLogToolWindow();
    fixture.showMainWindow();
    fixture.manager().show(logId());
    aide::Application::logger()->info("an info record");
    aide::Application::logger()->warn("a warning record");
    REQUIRE(QTest::qWaitFor([&] {
        return shownMessages(fixture.mainWindow()).contains("a warning record");
    }));
    auto* const filter =
        fixture.mainWindow().findChild<QComboBox*>("aide_logLevelFilter");
    REQUIRE(filter != nullptr);

    filter->setCurrentIndex(filter->findText("Warning"));
    const auto atWarning = shownMessages(fixture.mainWindow());
    filter->setCurrentIndex(filter->findText("Trace"));
    const auto atTrace = shownMessages(fixture.mainWindow());

    REQUIRE(atWarning.contains("a warning record"));
    REQUIRE_FALSE(atWarning.contains("an info record"));
    REQUIRE(atTrace.contains("an info record"));
}

namespace
{
    // The Log Tool Window, open and focused, with more records than fit.
    struct OpenLog : LogApplication
    {
        static constexpr int RECORDS{200};

        OpenLog()
        {
            app.enableLogToolWindow();
            showMainWindow();
            manager().show(logId());
            logRecords("filling the Log");
        }

        // Logs RECORDS records and waits until the Log shows the last one.
        void logRecords(const QString& text) const
        {
            for (int i = 0; i < RECORDS; ++i) {
                aide::Application::logger()->info("{} {}", text.toStdString(),
                                                  i);
            }
            const auto last = QString("%1 %2").arg(text).arg(RECORDS - 1);
            REQUIRE(QTest::qWaitFor(
                [&] { return shownMessages(mainWindow()).contains(last); }));
        }

        [[nodiscard]] QScrollBar& scrollBar() const
        {
            auto* const view = recordsView(mainWindow());
            REQUIRE(view != nullptr);
            return *view->verticalScrollBar();
        }

        [[nodiscard]] QCheckBox& autoScroll() const
        {
            auto* const box =
                mainWindow().findChild<QCheckBox*>("aide_logAutoScroll");
            REQUIRE(box != nullptr);
            return *box;
        }

        [[nodiscard]] bool isAtEnd() const
        {
            return QTest::qWaitFor([this] {
                return scrollBar().maximum() > 0 &&
                       scrollBar().value() == scrollBar().maximum();
            });
        }
    };
} // namespace

TEST_CASE("The Log Tool Window scrolls to new records", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const OpenLog log;

    REQUIRE(log.autoScroll().isChecked());
    REQUIRE(log.isAtEnd());
}

TEST_CASE("Scrolling up in the Log Tool Window pauses auto-scroll",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const OpenLog log;
    REQUIRE(log.isAtEnd());

    log.scrollBar().triggerAction(QAbstractSlider::SliderToMinimum);
    log.logRecords("logged while paused");

    REQUIRE_FALSE(log.autoScroll().isChecked());
    REQUIRE(log.scrollBar().value() == 0);
}

TEST_CASE("Turning auto-scroll back on scrolls to the newest record",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const OpenLog log;
    log.autoScroll().setChecked(false);
    log.scrollBar().setValue(0);
    log.logRecords("logged while off");
    const int whileOff = log.scrollBar().value();

    log.autoScroll().setChecked(true);

    REQUIRE(whileOff == 0);
    REQUIRE(log.isAtEnd());
}

namespace
{
    const aide::Action* activateAction(const aide::Application& app)
    {
        const auto& actions = app.actionRegistry()->actions();
        const auto it =
            actions.find(CONSTANTS().WINDOW_TOOL_WINDOWS.addLevel("Log"));
        return it == actions.end() ? nullptr : &it->second;
    }

    // Records the first popup menu @p open opens, then closes it. Works for
    // menus that block in exec() as well as for popup().
    QPointer<QMenu> openMenu(const std::function<void()>& open)
    {
        QPointer<QMenu> opened;
        QTimer timer;
        timer.setInterval(0);
        QObject::connect(&timer, &QTimer::timeout, &timer, [&] {
            auto* menu =
                qobject_cast<QMenu*>(QApplication::activePopupWidget());
            if (menu == nullptr) { return; }
            opened = menu;
            timer.stop();
            menu->close();
        });
        timer.start();
        open();
        REQUIRE(QTest::qWaitFor([&] { return !opened.isNull(); }));
        return opened;
    }

    QAction* findAction(const QList<QAction*>& actions, const QString& text)
    {
        const auto it = std::ranges::find_if(
            actions,
            [&text](const auto* action) { return action->text() == text; });
        return it == actions.end() ? nullptr : *it;
    }
} // namespace

TEST_CASE("The Log Tool Window has an icon", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const LogApplication fixture;
    REQUIRE(fixture.app.enableLogToolWindow());

    const auto* const button = fixture.mainWindow().findChild<QToolButton*>(
        "aide_toolWindowBarButton/Log");
    REQUIRE(button != nullptr);
    REQUIRE(button->icon().name() == "log");
    REQUIRE_FALSE(button->icon().isNull());
}

TEST_CASE("The Log Tool Window colors each level differently", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const LogApplication fixture;
    showOneRecordPerLevel(fixture);
    const auto& window = fixture.mainWindow();

    const QList<QColor> colors{foreground(levelCell(window, "colored info")),
                               foreground(levelCell(window, "colored warning")),
                               foreground(levelCell(window, "colored error"))};

    for (const auto& color : colors) {
        REQUIRE(color.isValid());
        REQUIRE(colors.count(color) == 1);
    }
}

TEST_CASE("The Log Tool Window highlights critical records", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const LogApplication fixture;
    showOneRecordPerLevel(fixture);
    const auto& window = fixture.mainWindow();

    REQUIRE(levelCell(window, "colored critical")
                .data(Qt::BackgroundRole)
                .value<QColor>()
                .isValid());
    REQUIRE_FALSE(levelCell(window, "colored error")
                      .data(Qt::BackgroundRole)
                      .value<QColor>()
                      .isValid());
}

TEST_CASE("The Log Tool Window uses lighter level colors on a dark palette",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const LogApplication fixture;
    showOneRecordPerLevel(fixture);
    const auto& window  = fixture.mainWindow();
    const auto original = QApplication::palette();

    auto light = original;
    light.setColor(QPalette::Base, Qt::white);
    QApplication::setPalette(light);
    const auto onLight = foreground(levelCell(window, "colored info"));

    auto dark = original;
    dark.setColor(QPalette::Base, Qt::black);
    QApplication::setPalette(dark);
    const auto onDark = foreground(levelCell(window, "colored info"));
    QApplication::setPalette(original);

    REQUIRE(onDark.lightness() > onLight.lightness());
}

TEST_CASE("The Log Tool Window has no default shortcut", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const LogApplication fixture;
    REQUIRE(fixture.app.enableLogToolWindow());

    const auto* const action = activateAction(fixture.app);

    REQUIRE(action != nullptr);
    REQUIRE(action->action->text() == "Log");
    REQUIRE(action->defaultKeySequences.isEmpty());
}

TEST_CASE("The client places the Log Tool Window and picks its shortcut",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const LogApplication fixture;
    const QKeySequence alt3{Qt::ALT | Qt::Key_3};

    REQUIRE(fixture.app.enableLogToolWindow(
        BuiltInToolWindowOptions{}
            .setDefaultPlace(ToolWindowAnchor::Right,
                             ToolWindowSplit::Secondary)
            .setInitiallyVisible(true)
            .setDefaultShortcut(alt3)));

    const auto* const action = activateAction(fixture.app);
    REQUIRE(action != nullptr);
    REQUIRE(action->defaultKeySequences == QList<QKeySequence>{alt3});
    REQUIRE(fixture.manager().anchor(logId()) == ToolWindowAnchor::Right);
    REQUIRE(fixture.manager().split(logId()) == ToolWindowSplit::Secondary);
    REQUIRE(fixture.manager().isVisible(logId()));
}

TEST_CASE("The Log Tool Window is enabled only once", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const LogApplication fixture;

    REQUIRE(fixture.app.enableLogToolWindow());
    REQUIRE_FALSE(fixture.app.enableLogToolWindow());
}

TEST_CASE("Without Tool Windows the Log Tool Window can't be enabled",
          "[Application]")
{
    const LogApplication fixture{false};

    REQUIRE_FALSE(fixture.app.enableLogToolWindow());
    REQUIRE_FALSE(fixture.manager().isRegistered(logId()));
}

TEST_CASE("The Log Tool Window declares its Help Topic", "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const LogApplication fixture;
    REQUIRE(fixture.app.enableLogToolWindow());

    const auto topics = fixture.app.declaredHelpTopics();

    REQUIRE(std::ranges::find(topics, HelpTopicId{"log-tool-window"}) !=
            topics.end());
}

TEST_CASE("Help in the Log Tool Window's options menu opens its Help Topic",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const LogApplication fixture;
    REQUIRE(fixture.app.enableLogToolWindow(
        BuiltInToolWindowOptions{}.setInitiallyVisible(true)));
    fixture.showMainWindow();
    QAbstractButton* options{nullptr};
    for (auto* button : fixture.mainWindow().findChildren<QAbstractButton*>(
             "aide_toolWindowOptions/Log")) {
        if (button->isVisible()) { options = button; }
    }
    REQUIRE(options != nullptr);

    const auto menu = openMenu([options] { options->click(); });
    REQUIRE(menu != nullptr);
    auto* const help = findAction(menu->actions(), "Help");
    REQUIRE(help != nullptr);
    help->trigger();

    REQUIRE(fixture.launcher->lastRequestedUrl ==
            std::string("https://x/help/log-tool-window/"));
}

TEST_CASE("Context Help in the Log Tool Window opens its Help Topic",
          "[Application]")
{
#ifndef AIDE_TEST_TOOL_WINDOWS_BUILT
    SKIP("aIDE is built without the Tool Windows component");
#endif
    const LogApplication fixture;
    REQUIRE(fixture.app.enableLogToolWindow(
        BuiltInToolWindowOptions{}.setInitiallyVisible(true)));
    fixture.showMainWindow();
    auto* const view = recordsView(fixture.mainWindow());
    REQUIRE(view != nullptr);
    view->setFocus();
    REQUIRE(QTest::qWaitFor([view] { return view->hasFocus(); }));

    QTest::keySequence(view, QKeySequence(QKeySequence::HelpContents));

    REQUIRE(fixture.launcher->lastRequestedUrl ==
            std::string("https://x/help/log-tool-window/"));
}
