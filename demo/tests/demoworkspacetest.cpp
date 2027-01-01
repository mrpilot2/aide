#include <optional>

#include <catch2/catch_test_macros.hpp>

#include <QStandardItem>
#include <QStandardItemModel>
#include <QStringList>

#include <aide/notificationmanager.hpp>
#include <aide/registration.hpp>

#include "demoworkspace.hpp"
#include "mocksettings.hpp"

using aide::NotificationManager;
using aide::Registration;
using aide::test::MockSettings;
using demo::DemoWorkspace;

namespace
{
    // The names below the project, the root of the Project tree.
    QStringList projectEntries(const QStandardItemModel& model)
    {
        QStringList names;
        const auto* project = model.item(0);
        for (int row = 0; row < project->rowCount(); ++row) {
            names << project->child(row)->text();
        }
        return names;
    }

    struct Workspace
    {
        MockSettings settings;
        NotificationManager notifications{settings};
        DemoWorkspace workspace{notifications};
    };
} // namespace

TEST_CASE("The demo workspace shows messages in the notification log", "[Demo]")
{
    Workspace demo;

    demo.workspace.showMessage("Hello");

    const auto logged = demo.notifications.notifications();
    REQUIRE(logged.size() == 1);
    REQUIRE(logged.front().content == "Hello");
    REQUIRE(logged.front().groupId == DemoWorkspace::messageGroupId());
    REQUIRE(
        demo.notifications.group(DemoWorkspace::messageGroupId()).has_value());
}

TEST_CASE("A project item is in the Project tree while it is registered",
          "[Demo]")
{
    Workspace demo;
    const auto& model  = demo.workspace.projectModel();
    const auto entries = projectEntries(model);
    std::optional<Registration> item{
        demo.workspace.registerProjectItem("notes.txt")};

    REQUIRE(projectEntries(model) == entries + QStringList{"notes.txt"});

    item.reset();

    REQUIRE(projectEntries(model) == entries);
}

TEST_CASE("Removing a project item keeps the ones registered after it",
          "[Demo]")
{
    Workspace demo;
    const auto& model  = demo.workspace.projectModel();
    const auto entries = projectEntries(model);
    std::optional<Registration> first{
        demo.workspace.registerProjectItem("first.txt")};
    [[maybe_unused]] const auto second =
        demo.workspace.registerProjectItem("second.txt");

    first.reset();

    REQUIRE(projectEntries(model) == entries + QStringList{"second.txt"});
}
