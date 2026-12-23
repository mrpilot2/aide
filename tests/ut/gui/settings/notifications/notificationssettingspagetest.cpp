#include <memory>

#include <catch2/catch_test_macros.hpp>

#include <QCheckBox>
#include <QComboBox>
#include <QTableView>

#include <aide/hierarchicalid.hpp>
#include <aide/notificationmanager.hpp>

#include "mocksettings.hpp"
#include "settings/notifications/notificationgrouptablemodel.hpp"
#include "settings/notifications/notificationssettingspage.hpp"

using aide::HierarchicalId;
using aide::NotificationDisplayType;
using aide::NotificationGroup;
using aide::NotificationManager;
using aide::core::NotificationGroupTableModel;
using aide::gui::NotificationsSettingsPage;
using aide::test::MockSettings;

namespace
{
    void registerGroup(NotificationManager& manager, const char* id,
                       const QString& displayName)
    {
        manager.registerGroup(NotificationGroup{
            .id                 = HierarchicalId(id),
            .displayName        = displayName,
            .defaultDisplayType = NotificationDisplayType::Balloon});
    }

    void registerBuildGroup(NotificationManager& manager)
    {
        registerGroup(manager, "build", "Build");
    }

    void registerDeployGroup(NotificationManager& manager)
    {
        registerGroup(manager, "deploy", "Deploy");
    }

    QAbstractItemModel& groupModel(NotificationsSettingsPage& page)
    {
        return *page.widget()->findChild<QTableView*>()->model();
    }

    void setPopupType(NotificationsSettingsPage& page, int row,
                      NotificationDisplayType type)
    {
        auto& model = groupModel(page);
        model.setData(
            model.index(row, NotificationGroupTableModel::PopupTypeColumn),
            static_cast<int>(type));
    }

    NotificationDisplayType savedDisplayType(MockSettings& settings,
                                             const char* group)
    {
        return static_cast<NotificationDisplayType>(
            settings
                .value(HierarchicalId("notifications")(group)("displayType"))
                .toInt());
    }
} // namespace

TEST_CASE("NotificationsSettingsPage initial state",
          "[NotificationsSettingsPage]")
{
    MockSettings settings;
    NotificationManager manager{settings};
    registerBuildGroup(manager);

    NotificationsSettingsPage page{manager, settings};

    SECTION("is not modified")
    {
        REQUIRE_FALSE(page.isModified());
    }

    SECTION("Do Not Disturb reflects the manager")
    {
        const auto* checkBox = page.widget()->findChild<QCheckBox*>();
        REQUIRE(checkBox != nullptr);
        REQUIRE_FALSE(checkBox->isChecked());
    }

    SECTION("table has one row per registered group")
    {
        const auto* tableView = page.widget()->findChild<QTableView*>();
        REQUIRE(tableView != nullptr);
        REQUIRE(tableView->model()->rowCount() == 1);
    }
}

TEST_CASE("NotificationsSettingsPage modified detection",
          "[NotificationsSettingsPage]")
{
    MockSettings settings;
    NotificationManager manager{settings};
    registerBuildGroup(manager);

    NotificationsSettingsPage page{manager, settings};

    SECTION("Do Not Disturb toggle marks page modified")
    {
        auto* checkBox = page.widget()->findChild<QCheckBox*>();
        REQUIRE(checkBox != nullptr);
        checkBox->setChecked(true);
        REQUIRE(page.isModified());
    }

    SECTION("placement change marks page modified")
    {
        auto* combo = page.widget()->findChild<QComboBox*>();
        REQUIRE(combo != nullptr);
        combo->setCurrentIndex(combo->currentIndex() == 0 ? 1 : 0); // NOLINT
        REQUIRE(page.isModified());
    }
}

TEST_CASE("NotificationsSettingsPage apply", "[NotificationsSettingsPage]")
{
    MockSettings settings;
    NotificationManager manager{settings};
    registerBuildGroup(manager);

    NotificationsSettingsPage page{manager, settings};

    SECTION("persists Do Not Disturb to the manager")
    {
        auto* checkBox = page.widget()->findChild<QCheckBox*>();
        REQUIRE(checkBox != nullptr);
        checkBox->setChecked(true);

        page.apply();

        REQUIRE(manager.doNotDisturb());
        REQUIRE_FALSE(page.isModified());
    }
}

TEST_CASE("NotificationsSettingsPage reset", "[NotificationsSettingsPage]")
{
    MockSettings settings;
    NotificationManager manager{settings};
    registerBuildGroup(manager);

    NotificationsSettingsPage page{manager, settings};

    SECTION("discards unapplied changes")
    {
        auto* checkBox = page.widget()->findChild<QCheckBox*>();
        REQUIRE(checkBox != nullptr);
        checkBox->setChecked(true);
        REQUIRE(page.isModified());

        page.reset();

        REQUIRE_FALSE(page.isModified());
        REQUIRE_FALSE(checkBox->isChecked());
    }
}

TEST_CASE("NotificationsSettingsPage drops a removed group at once",
          "[NotificationsSettingsPage]")
{
    MockSettings settings;
    NotificationManager manager{settings};
    registerBuildGroup(manager);
    registerDeployGroup(manager);
    NotificationsSettingsPage page{manager, settings};
    REQUIRE(groupModel(page).rowCount() == 2);

    manager.removeGroup(HierarchicalId("build"));

    REQUIRE(groupModel(page).rowCount() == 1);
    REQUIRE_FALSE(page.matches("build"));
    REQUIRE(page.matches("deploy"));
    REQUIRE_FALSE(page.isModified());
}

TEST_CASE(
    "NotificationsSettingsPage keeps unapplied changes to other groups when a "
    "group is removed",
    "[NotificationsSettingsPage]")
{
    MockSettings settings;
    NotificationManager manager{settings};
    registerBuildGroup(manager);
    registerDeployGroup(manager);
    NotificationsSettingsPage page{manager, settings};
    setPopupType(page, 1, NotificationDisplayType::StickyBalloon);

    manager.removeGroup(HierarchicalId("build"));

    REQUIRE(page.isModified());
    page.apply();
    REQUIRE(savedDisplayType(settings, "deploy") ==
            NotificationDisplayType::StickyBalloon);
}

TEST_CASE(
    "NotificationsSettingsPage keeps the saved choice for a removed group and "
    "discards an unapplied one",
    "[NotificationsSettingsPage]")
{
    MockSettings settings;
    NotificationManager manager{settings};
    registerBuildGroup(manager);
    registerDeployGroup(manager);
    settings.setValue(HierarchicalId("notifications")("build")("displayType"),
                      static_cast<int>(NotificationDisplayType::None));
    NotificationsSettingsPage page{manager, settings};
    setPopupType(page, 0, NotificationDisplayType::StickyBalloon);

    manager.removeGroup(HierarchicalId("build"));

    REQUIRE_FALSE(page.isModified());
    page.apply();
    REQUIRE(savedDisplayType(settings, "build") ==
            NotificationDisplayType::None);
}

TEST_CASE("NotificationsSettingsPage search", "[NotificationsSettingsPage]")
{
    MockSettings settings;
    NotificationManager manager{settings};
    registerBuildGroup(manager);

    NotificationsSettingsPage page{manager, settings};

    SECTION("matches a registered group's id")
    {
        REQUIRE(page.matches("build"));
    }

    SECTION("matches a registered group's display name")
    {
        REQUIRE(page.matches("Build"));
    }

    SECTION("does not match an unrelated pattern")
    {
        REQUIRE_FALSE(page.matches("nonexistent"));
    }
}
