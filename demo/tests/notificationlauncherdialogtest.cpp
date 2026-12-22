#include <algorithm>
#include <optional>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QComboBox>
#include <QGroupBox>
#include <QPushButton>
#include <QTest>
#include <QTimer>

#include <aide/aidesettingsprovider.hpp>
#include <aide/gui/widgets/banner.hpp>
#include <aide/gui/widgets/gotittooltip.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/mainwindowinterface.hpp>
#include <aide/notification.hpp>
#include <aide/notificationgroup.hpp>
#include <aide/notificationid.hpp>
#include <aide/notificationmanagerinterface.hpp>
#include <aide/settingsinterface.hpp>

#include "notificationdemodialog.hpp"
#include "notificationlauncherdialog.hpp"
#include "testhelpers.hpp"

using aide::AideSettingsProvider;
using aide::HierarchicalId;
using aide::Notification;
using aide::NotificationDisplayType;
using aide::NotificationGroup;
using aide::NotificationId;
using aide::NotificationManagerInterface;
using aide::NotificationType;
using aide::core::MainWindowInterface;
using aide::widgets::Banner;
using aide::widgets::GotItTooltip;
using demo::NotificationDemoDialog;
using demo::NotificationLauncherDialog;
using demo::test::findButton;

namespace
{
    // Records every post() call so the acceptance criteria for #164 (which
    // buttons post which notification, to which group) can be asserted
    // without a real balloon host or main window.
    class FakeNotificationManager : public NotificationManagerInterface
    {
    public:
        [[nodiscard]] const std::vector<Notification>& posted() const
        {
            return m_posted;
        }

        void registerGroup(NotificationGroup group) override
        {
            m_groups.push_back(std::move(group));
        }

        bool removeGroup(const HierarchicalId& id) override
        {
            return std::erase_if(m_groups, [&id](const auto& group) {
                       return group.id == id;
                   }) > 0;
        }

        [[nodiscard]] std::optional<NotificationGroup> group(
            const HierarchicalId& /*id*/) const override
        {
            return std::nullopt;
        }

        [[nodiscard]] std::vector<NotificationGroup> groups() const override
        {
            return m_groups;
        }

        NotificationId post(Notification notification) override
        {
            m_posted.push_back(std::move(notification));
            return NotificationId{m_posted.size()};
        }

        void remove(NotificationId /*id*/) override {}

        void markRead(NotificationId /*id*/) override {}

        void clearAll() override { m_posted.clear(); }

        [[nodiscard]] std::vector<Notification> notifications() const override
        {
            return m_posted;
        }

        [[nodiscard]] std::optional<Notification> notification(
            NotificationId /*id*/) const override
        {
            return std::nullopt;
        }

        [[nodiscard]] bool isRead(NotificationId /*id*/) const override
        {
            return false;
        }

        [[nodiscard]] NotificationDisplayType resolvedDisplayType(
            NotificationId /*id*/) const override
        {
            return NotificationDisplayType::None;
        }

        [[nodiscard]] bool doNotDisturb() const override { return false; }

        void setDoNotDisturb(bool /*enabled*/) override {}

        [[nodiscard]] bool hasUnread() const override { return false; }

        void markRead() override {}

    private:
        std::vector<Notification> m_posted;
        std::vector<NotificationGroup> m_groups;
    };

    // Records addBanner()/removeBanner() calls so the #167 acceptance
    // criteria (stacking on every click, "Clear all" removing everything
    // tracked so far) can be asserted without a real MainWindow.
    class FakeMainWindow : public MainWindowInterface
    {
    public:
        void restoreGeometryAndState(QByteArray /*geometry*/,
                                     QByteArray /*state*/) override
        {}

        Banner* addBanner(NotificationType type,
                          const QString& message) override
        {
            // NOLINTNEXTLINE(cppcoreguidelines-owning-memory)
            auto* banner = new Banner(type, message, this);
            m_added.push_back(banner);
            return banner;
        }

        void removeBanner(Banner* banner) override
        {
            m_removed.push_back(banner);
            banner->deleteLater();
        }

        [[nodiscard]] aide::widgets::NotificationView* notificationLogView()
            const override
        {
            return nullptr;
        }

        [[nodiscard]] const std::vector<Banner*>& added() const
        {
            return m_added;
        }

        [[nodiscard]] const std::vector<Banner*>& removed() const
        {
            return m_removed;
        }

    private:
        std::vector<Banner*> m_added;
        std::vector<Banner*> m_removed;
    };

    const QGroupBox* findGroupBox(const QWidget& parent, const QString& title)
    {
        const auto groups = parent.findChildren<QGroupBox*>();
        const auto it     = std::ranges::find_if(
            groups,
            [&title](const auto* group) { return group->title() == title; });
        return it == groups.end() ? nullptr : *it;
    }

    constexpr int PUMP_ITERATIONS{5};

    void pump()
    {
        for (int i = 0; i < PUMP_ITERATIONS; ++i) {
            QApplication::processEvents();
        }
    }

    // Same key convention as gotittooltip.cpp's file-local gotItKey(): not
    // exported, so the demo section's fixed id has to be duplicated here to
    // reset the seen-count gate between SECTIONs sharing the process-wide
    // AideSettingsProvider (see catch_main.cpp).
    constexpr auto GOT_IT_DEMO_ID = "demo.launcher.gotit";

    void resetGotItSeenFlag()
    {
        if (const auto settings = AideSettingsProvider::unversionableSettings();
            settings != nullptr) {
            settings->removeKey(
                HierarchicalId("aide")("gotit")(GOT_IT_DEMO_ID));
        }
    }

    // The tooltip is reparented (in showGotIt()) to the target's window,
    // i.e. somewhere under dialog once shown, so it's found via
    // dialog.findChildren<>() rather than topLevelWidgets(). Dismissed/
    // never-shown instances stay around until their deleteLater() is
    // actually processed, so only a visible one counts as "currently
    // showing".
    GotItTooltip* findVisibleTooltip(const QWidget& root)
    {
        for (auto* tooltip : root.findChildren<GotItTooltip*>()) {
            if (tooltip->isVisible()) { return tooltip; }
        }
        return nullptr;
    }

    // One position's worth of the "show every position" loop, pulled out of
    // its TEST_CASE so that function's cognitive complexity (clang-tidy caps
    // it around 25) stays under the for-loop-plus-several-REQUIRE budget.
    void showAndDismissGotIt(const QWidget& root, QComboBox& positionCombo,
                             int index, QPushButton& showButton,
                             QPushButton& resetButton)
    {
        positionCombo.setCurrentIndex(index);
        QTest::mouseClick(&showButton, Qt::LeftButton);
        pump();

        auto* tooltip = findVisibleTooltip(root);
        REQUIRE(tooltip != nullptr);
        REQUIRE(tooltip->isVisible());

        // Dismiss via its own "Got it" button (rather than close()) so the
        // process-wide one-tooltip-at-a-time queue (see gotittooltip.cpp) is
        // left clean for the next iteration's Show click.
        auto* gotItButton = tooltip->findChild<QPushButton*>();
        REQUIRE(gotItButton != nullptr);
        QTest::mouseClick(gotItButton, Qt::LeftButton);
        pump();

        // The seen-count gate holds after one dismissal (verified by its own
        // TEST_CASE below); reset here so every position in this loop gets
        // its own Show.
        QTest::mouseClick(&resetButton, Qt::LeftButton);
    }
} // namespace

TEST_CASE("A NotificationLauncherDialog", "[NotificationLauncherDialog]")
{
    FakeNotificationManager manager;
    FakeMainWindow mainWindow;
    const HierarchicalId balloonGroupId{HierarchicalId("Demo")("Balloon")};
    const HierarchicalId stickyGroupId{
        HierarchicalId("Demo")("Sticky Balloon")};

    NotificationLauncherDialog dialog(manager, mainWindow, balloonGroupId,
                                      stickyGroupId);
    dialog.show();
    [[maybe_unused]] const bool exposed = QTest::qWaitForWindowExposed(&dialog);

    SECTION("has a Balloon group box")
    {
        const auto* group = dialog.findChild<QGroupBox*>();
        REQUIRE(group != nullptr);
        REQUIRE(group->title() == "Balloon");
    }

    SECTION(
        "Info button posts an Information notification to the balloon "
        "group")
    {
        QTest::mouseClick(findButton(dialog, "Info"), Qt::LeftButton);

        REQUIRE(manager.posted().size() == 1);
        CHECK(manager.posted().back().type == NotificationType::Information);
        CHECK(manager.posted().back().groupId == balloonGroupId);
    }

    SECTION(
        "Success button posts a Success notification to the balloon "
        "group")
    {
        QTest::mouseClick(findButton(dialog, "Success"), Qt::LeftButton);

        REQUIRE(manager.posted().size() == 1);
        CHECK(manager.posted().back().type == NotificationType::Success);
        CHECK(manager.posted().back().groupId == balloonGroupId);
    }

    SECTION(
        "Warning button posts a Warning notification to the balloon "
        "group")
    {
        QTest::mouseClick(findButton(dialog, "Warning"), Qt::LeftButton);

        REQUIRE(manager.posted().size() == 1);
        CHECK(manager.posted().back().type == NotificationType::Warning);
        CHECK(manager.posted().back().groupId == balloonGroupId);
    }

    SECTION("Error button posts an Error notification to the balloon group")
    {
        QTest::mouseClick(findButton(dialog, "Error"), Qt::LeftButton);

        REQUIRE(manager.posted().size() == 1);
        CHECK(manager.posted().back().type == NotificationType::Error);
        CHECK(manager.posted().back().groupId == balloonGroupId);
    }

    SECTION(
        "\"With 2 actions\" button posts a notification carrying two "
        "actions")
    {
        QTest::mouseClick(findButton(dialog, "With 2 actions"), Qt::LeftButton);

        REQUIRE(manager.posted().size() == 1);
        CHECK(manager.posted().back().groupId == balloonGroupId);
        REQUIRE(manager.posted().back().actions.size() == 2);
    }

    SECTION("Sticky button posts to the sticky balloon group")
    {
        QTest::mouseClick(findButton(dialog, "Sticky"), Qt::LeftButton);

        REQUIRE(manager.posted().size() == 1);
        CHECK(manager.posted().back().groupId == stickyGroupId);
    }
}

TEST_CASE("A NotificationLauncherDialog has a Dialog banner group box",
          "[NotificationLauncherDialog]")
{
    FakeNotificationManager manager;
    FakeMainWindow mainWindow;
    const HierarchicalId balloonGroupId{HierarchicalId("Demo")("Balloon")};
    const HierarchicalId stickyGroupId{
        HierarchicalId("Demo")("Sticky Balloon")};

    const NotificationLauncherDialog dialog(manager, mainWindow, balloonGroupId,
                                            stickyGroupId);

    bool found = false;
    for (const auto* group : dialog.findChildren<QGroupBox*>()) {
        if (group->title() == "Dialog banner") { found = true; }
    }
    REQUIRE(found);
    REQUIRE(findButton(dialog, "Open dialog banner demo") != nullptr);
}

TEST_CASE(
    "The Open dialog banner demo button shows a NotificationDemoDialog "
    "whose severity buttons drive its own banner slot",
    "[NotificationLauncherDialog]")
{
    FakeNotificationManager manager;
    FakeMainWindow mainWindow;
    const HierarchicalId balloonGroupId{HierarchicalId("Demo")("Balloon")};
    const HierarchicalId stickyGroupId{
        HierarchicalId("Demo")("Sticky Balloon")};

    NotificationLauncherDialog dialog(manager, mainWindow, balloonGroupId,
                                      stickyGroupId);
    dialog.show();
    [[maybe_unused]] const bool exposed = QTest::qWaitForWindowExposed(&dialog);
    pump();

    auto* openButton = findButton(dialog, "Open dialog banner demo");
    REQUIRE(openButton != nullptr);

    bool demoDialogFound      = false;
    bool warningButtonFound   = false;
    int bannerCountAfterClick = -1;

    // NotificationDemoDialog::exec() blocks this thread until it closes, so
    // the interaction with it has to be scheduled to run from inside its own
    // nested event loop rather than after QTest::mouseClick() returns.
    // Assertions themselves stay outside the lambda: throwing a Catch2
    // REQUIRE failure across a Qt nested event loop is not something Qt's
    // dispatcher is expected to handle cleanly.
    QTimer::singleShot(0, [&dialog, &demoDialogFound, &warningButtonFound,
                           &bannerCountAfterClick]() {
        auto* demoDialog = dialog.findChild<NotificationDemoDialog*>();
        demoDialogFound  = (demoDialog != nullptr);
        if (demoDialog == nullptr) { return; }

        auto* warningButton = findButton(*demoDialog, "Warning");
        warningButtonFound  = (warningButton != nullptr);
        if (warningButton != nullptr) {
            QTest::mouseClick(warningButton, Qt::LeftButton);
            bannerCountAfterClick =
                static_cast<int>(demoDialog->findChildren<Banner*>().size());
        }

        demoDialog->close();
    });
    QTest::mouseClick(openButton, Qt::LeftButton);

    REQUIRE(demoDialogFound);
    REQUIRE(warningButtonFound);
    REQUIRE(bannerCountAfterClick == 1);
}

TEST_CASE("A NotificationLauncherDialog has an Editor banner group box",
          "[NotificationLauncherDialog]")
{
    FakeNotificationManager manager;
    FakeMainWindow mainWindow;
    const HierarchicalId balloonGroupId{HierarchicalId("Demo")("Balloon")};
    const HierarchicalId stickyGroupId{
        HierarchicalId("Demo")("Sticky Balloon")};

    const NotificationLauncherDialog dialog(manager, mainWindow, balloonGroupId,
                                            stickyGroupId);

    const auto* editorBannerGroup = findGroupBox(dialog, "Editor banner");
    REQUIRE(editorBannerGroup != nullptr);
    REQUIRE(findButton(*editorBannerGroup, "Info") != nullptr);
    REQUIRE(findButton(*editorBannerGroup, "Success") != nullptr);
    REQUIRE(findButton(*editorBannerGroup, "Warning") != nullptr);
    REQUIRE(findButton(*editorBannerGroup, "Error") != nullptr);
    REQUIRE(findButton(*editorBannerGroup, "Clear all") != nullptr);
}

TEST_CASE(
    "Each editor banner severity button adds a stacked banner via the main "
    "window",
    "[NotificationLauncherDialog]")
{
    FakeNotificationManager manager;
    FakeMainWindow mainWindow;
    const HierarchicalId balloonGroupId{HierarchicalId("Demo")("Balloon")};
    const HierarchicalId stickyGroupId{
        HierarchicalId("Demo")("Sticky Balloon")};

    const NotificationLauncherDialog dialog(manager, mainWindow, balloonGroupId,
                                            stickyGroupId);

    const auto* editorBannerGroup = findGroupBox(dialog, "Editor banner");
    REQUIRE(editorBannerGroup != nullptr);

    QTest::mouseClick(findButton(*editorBannerGroup, "Info"), Qt::LeftButton);
    QTest::mouseClick(findButton(*editorBannerGroup, "Success"),
                      Qt::LeftButton);
    QTest::mouseClick(findButton(*editorBannerGroup, "Warning"),
                      Qt::LeftButton);
    QTest::mouseClick(findButton(*editorBannerGroup, "Error"), Qt::LeftButton);

    REQUIRE(mainWindow.added().size() == 4);
    for (const auto* banner : mainWindow.added()) {
        CHECK(banner != nullptr);
    }
    CHECK(mainWindow.removed().empty());
}

TEST_CASE("Clear all removes every tracked editor banner from the main window",
          "[NotificationLauncherDialog]")
{
    FakeNotificationManager manager;
    FakeMainWindow mainWindow;
    const HierarchicalId balloonGroupId{HierarchicalId("Demo")("Balloon")};
    const HierarchicalId stickyGroupId{
        HierarchicalId("Demo")("Sticky Balloon")};

    const NotificationLauncherDialog dialog(manager, mainWindow, balloonGroupId,
                                            stickyGroupId);

    const auto* editorBannerGroup = findGroupBox(dialog, "Editor banner");
    REQUIRE(editorBannerGroup != nullptr);

    QTest::mouseClick(findButton(*editorBannerGroup, "Info"), Qt::LeftButton);
    QTest::mouseClick(findButton(*editorBannerGroup, "Warning"),
                      Qt::LeftButton);
    REQUIRE(mainWindow.added().size() == 2);

    QTest::mouseClick(findButton(*editorBannerGroup, "Clear all"),
                      Qt::LeftButton);

    REQUIRE(mainWindow.removed().size() == 2);
    CHECK(std::is_permutation(mainWindow.removed().begin(),
                              mainWindow.removed().end(),
                              mainWindow.added().begin()));
}

TEST_CASE("A NotificationLauncherDialog has a Got it group box",
          "[NotificationLauncherDialog]")
{
    FakeNotificationManager manager;
    FakeMainWindow mainWindow;
    const HierarchicalId balloonGroupId{HierarchicalId("Demo")("Balloon")};
    const HierarchicalId stickyGroupId{
        HierarchicalId("Demo")("Sticky Balloon")};

    const NotificationLauncherDialog dialog(manager, mainWindow, balloonGroupId,
                                            stickyGroupId);

    bool found = false;
    for (const auto* group : dialog.findChildren<QGroupBox*>()) {
        if (group->title() == "Got it") { found = true; }
    }
    REQUIRE(found);
}

TEST_CASE("Show raises a GotItTooltip for every offered position",
          "[NotificationLauncherDialog]")
{
    resetGotItSeenFlag();

    FakeNotificationManager manager;
    FakeMainWindow mainWindow;
    const HierarchicalId balloonGroupId{HierarchicalId("Demo")("Balloon")};
    const HierarchicalId stickyGroupId{
        HierarchicalId("Demo")("Sticky Balloon")};

    NotificationLauncherDialog dialog(manager, mainWindow, balloonGroupId,
                                      stickyGroupId);
    dialog.show();
    [[maybe_unused]] const bool exposed = QTest::qWaitForWindowExposed(&dialog);
    pump();

    auto* showButton  = findButton(dialog, "Show");
    auto* resetButton = findButton(dialog, "Reset seen flag");
    REQUIRE(showButton != nullptr);
    REQUIRE(resetButton != nullptr);

    auto* positionCombo = dialog.findChild<QComboBox*>();
    REQUIRE(positionCombo != nullptr);
    REQUIRE(positionCombo->count() == 3);

    for (int index = 0; index < positionCombo->count(); ++index) {
        showAndDismissGotIt(dialog, *positionCombo, index, *showButton,
                            *resetButton);
    }
}

TEST_CASE("The \"Got it\" section of a NotificationLauncherDialog",
          "[NotificationLauncherDialog]")
{
    resetGotItSeenFlag();

    FakeNotificationManager manager;
    FakeMainWindow mainWindow;
    const HierarchicalId balloonGroupId{HierarchicalId("Demo")("Balloon")};
    const HierarchicalId stickyGroupId{
        HierarchicalId("Demo")("Sticky Balloon")};

    NotificationLauncherDialog dialog(manager, mainWindow, balloonGroupId,
                                      stickyGroupId);
    dialog.show();
    [[maybe_unused]] const bool exposed = QTest::qWaitForWindowExposed(&dialog);
    pump();

    auto* showButton  = findButton(dialog, "Show");
    auto* resetButton = findButton(dialog, "Reset seen flag");
    REQUIRE(showButton != nullptr);
    REQUIRE(resetButton != nullptr);

    SECTION("Show does not reshow the tooltip once it has been dismissed")
    {
        QTest::mouseClick(showButton, Qt::LeftButton);
        pump();

        auto* tooltip = findVisibleTooltip(dialog);
        REQUIRE(tooltip != nullptr);
        auto* gotItButton = tooltip->findChild<QPushButton*>();
        REQUIRE(gotItButton != nullptr);
        QTest::mouseClick(gotItButton, Qt::LeftButton);
        pump();

        REQUIRE(findVisibleTooltip(dialog) == nullptr);

        QTest::mouseClick(showButton, Qt::LeftButton);
        pump();

        REQUIRE(findVisibleTooltip(dialog) == nullptr);
    }

    SECTION("Reset seen flag reshows the tooltip afterwards")
    {
        QTest::mouseClick(showButton, Qt::LeftButton);
        pump();

        auto* firstTooltip = findVisibleTooltip(dialog);
        REQUIRE(firstTooltip != nullptr);
        auto* gotItButton = firstTooltip->findChild<QPushButton*>();
        REQUIRE(gotItButton != nullptr);
        QTest::mouseClick(gotItButton, Qt::LeftButton);
        pump();

        REQUIRE(findVisibleTooltip(dialog) == nullptr);

        QTest::mouseClick(resetButton, Qt::LeftButton);
        QTest::mouseClick(showButton, Qt::LeftButton);
        pump();

        auto* secondTooltip = findVisibleTooltip(dialog);
        REQUIRE(secondTooltip != nullptr);
        REQUIRE(secondTooltip->isVisible());

        secondTooltip->close();
    }
}
