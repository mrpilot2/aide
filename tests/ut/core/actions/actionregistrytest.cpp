#include <array>
#include <utility>

#include <catch2/catch_test_macros.hpp>

#include <QAction>
#include <QApplication>
#include <QKeySequence>
#include <QMenu>

#include <aide/hierarchicalid.hpp>

#include "actions/actionregistry.hpp"
#include "mocksettings.hpp"
#include "nulllogger.hpp"

using aide::ActionRegistry;
using aide::HierarchicalId;
using aide::test::MockSettings;
using aide::test::NullLogger;

TEST_CASE("A new action registry ")
{
    SECTION(" has no actions registered")
    {
        MockSettings settings;
        const ActionRegistry registry{settings, std::make_shared<NullLogger>()};

        REQUIRE(registry.actions().empty());
    }
}

TEST_CASE("Any action registry ")
{
    MockSettings settings;
    ActionRegistry registry{settings, std::make_shared<NullLogger>()};

    QApplication::setApplicationName("aide_test");
    QApplication::setOrganizationName("aide_company");

    SECTION("can register an action with description and default key sequence")
    {
        auto action = std::make_unique<QAction>("&File", nullptr);
        const HierarchicalId id{HierarchicalId("MainMenu")("File")};
        const QKeySequence defaultKeySequence(QKeySequence::Quit);
        const std::string description("Quit the application");

        registry.registerAction(action.get(), id, description,
                                {defaultKeySequence});

        REQUIRE(registry.actions().size() == 1);
    }

    SECTION("can register an action with description only")
    {
        auto action = std::make_unique<QAction>("&File", nullptr);
        const HierarchicalId id{HierarchicalId("MainMenu")("File")};
        const std::string description("Quit the application");

        registry.registerAction(action.get(), id, description);

        REQUIRE(registry.actions().size() == 1);
        REQUIRE(action->shortcut().isEmpty());
        REQUIRE(action->statusTip().toStdString() == "Quit the application");
    }

    SECTION("can register an action with key sequence but without description")
    {
        auto action = std::make_unique<QAction>("&File", nullptr);
        const HierarchicalId id{HierarchicalId("MainMenu")("File")};
        const QKeySequence defaultKeySequence(QKeySequence::Quit);

        registry.registerAction(action.get(), id, {defaultKeySequence});

        REQUIRE(registry.actions().size() == 1);
        REQUIRE(action->shortcut() == QKeySequence(QKeySequence::Quit));
        REQUIRE(action->statusTip().isEmpty());
    }

    SECTION("can register an action without key sequence and description")
    {
        auto action = std::make_unique<QAction>("&File", nullptr);
        const HierarchicalId id{HierarchicalId("MainMenu")("File")};

        registry.registerAction(action.get(), id);

        REQUIRE(registry.actions().size() == 1);
        REQUIRE(registry.actions().at(id).defaultKeySequences.isEmpty());
        REQUIRE(registry.actions().at(id).description.empty());
    }

    SECTION("does not allow duplicate actions")
    {
        auto action = std::make_unique<QAction>("&File", nullptr);
        const HierarchicalId id{HierarchicalId("MainMenu")("File")};

        registry.registerAction(action.get(), id);
        registry.registerAction(action.get(), id);

        REQUIRE(registry.actions().size() == 1);
    }

    SECTION("allows multiple key sequences")
    {
        auto action = std::make_unique<QAction>("&File", nullptr);
        const HierarchicalId id{HierarchicalId("MainMenu")("File")};

        registry.registerAction(
            action.get(), id,
            std::vector({QKeySequence("Alt+F4"), QKeySequence("Alt+F3")}));

        REQUIRE(registry.actions().at(id).defaultKeySequences.size() == 2);
        REQUIRE(action->shortcuts().size() == 2);
    }

    SECTION("overwrites key sequences from settings if present")
    {
        auto action = std::make_unique<QAction>("&File", nullptr);
        const HierarchicalId id{HierarchicalId("MainMenu")("File")};

        const auto settingsKey{HierarchicalId("Keymap")("MainMenu")("File")};

        settings.setValue(settingsKey, QKeySequence("5"));

        registry.registerAction(action.get(), id,
                                std::vector({QKeySequence("4")}));

        REQUIRE(action->shortcuts().size() == 1);
        REQUIRE(action->shortcuts() ==
                QList<QKeySequence>({QKeySequence("5")}));
    }
    SECTION("allows to overwrite key sequences with empty key sequence")
    {
        auto action = std::make_unique<QAction>("&File", nullptr);
        const HierarchicalId id{HierarchicalId("MainMenu")("File")};

        const auto settingsKey{HierarchicalId("Keymap")("MainMenu")("File")};

        settings.setValue(settingsKey, QKeySequence());

        registry.registerAction(action.get(), id,
                                std::vector({QKeySequence("Alt+F4")}));

        REQUIRE(action->shortcuts().isEmpty());
    }

    SECTION("allows to modify shortcuts for an action id")
    {
        auto action = std::make_unique<QAction>("&File", nullptr);
        const HierarchicalId id{HierarchicalId("MainMenu")("File")};

        const auto settingsKey{HierarchicalId("Keymap")("MainMenu")("File")};

        settings.setValue(settingsKey, QKeySequence("F5"));

        registry.registerAction(action.get(), id,
                                std::vector({QKeySequence("F4")}));

        registry.modifyShortcutsForAction(id, QList({QKeySequence("F6")}));

        REQUIRE(action->shortcuts() ==
                QList<QKeySequence>({QKeySequence("F6")}));
        REQUIRE(registry.actions().at(id).keySequences ==
                QList<QKeySequence>({QKeySequence("F6")}));
        REQUIRE(settings.value(settingsKey).toString().toStdString() == "F6");
    }

    SECTION("uses default shortcuts if modified shortcuts equal default")
    {
        auto action = std::make_unique<QAction>("&File", nullptr);
        const HierarchicalId id{HierarchicalId("MainMenu")("File")};

        const auto settingsKey{HierarchicalId("Keymap")("MainMenu")("File")};

        settings.setValue(settingsKey, QKeySequence("F5"));

        registry.registerAction(action.get(), id,
                                std::vector({QKeySequence("F4")}));

        registry.modifyShortcutsForAction(id, QList({QKeySequence("F4")}));

        REQUIRE(action->shortcuts() ==
                QList<QKeySequence>({QKeySequence("F4")}));
        REQUIRE(registry.actions().at(id).keySequences.isEmpty());
        REQUIRE(settings.value(settingsKey) == QVariant());
    }

    SECTION("added action can be retrieved from registry")
    {
        auto action = std::make_unique<QAction>("&File", nullptr);
        const HierarchicalId id{HierarchicalId("MainMenu")("File")};

        registry.registerAction(action.get(), id,
                                std::vector({QKeySequence("F4")}));

        REQUIRE(registry.action(id).has_value());
        // clang-format off
        REQUIRE(registry.action(id).value() == action.get()); // NOLINT(bugprone-unchecked-optional-access)
        // clang-format on
    }

    SECTION("non existing actions are received as empty optional")
    {
        const HierarchicalId id{HierarchicalId("MainMenu")("File")};

        REQUIRE(!registry.action(id).has_value());
    }

    SECTION("allows to add a new menu container")
    {
        const auto* ptr =
            registry.createMenu(HierarchicalId("MainMenu")("File"));

        REQUIRE(ptr != nullptr);

        // NOLINTNEXTLINE normally Qt takes ownership of the menu and deletes it
        delete ptr->menu();
    }

    SECTION("returns the same menu container if it's already registered")
    {
        const auto* firstInsertion =
            registry.createMenu(HierarchicalId("MainMenu")("File"));

        const auto* secondInsertion =
            registry.createMenu(HierarchicalId("MainMenu")("File"));

        REQUIRE(firstInsertion == secondInsertion);

        // NOLINTNEXTLINE normally Qt takes ownership of the menu and deletes it
        delete firstInsertion->menu();
    }

    SECTION("added menu containers can be retrieved from registry")
    {
        const auto id{HierarchicalId("MainMenu")("File")};
        const auto* ptr = registry.createMenu(id);

        auto result = registry.getMenuContainer(id);

        REQUIRE(result.has_value());

        REQUIRE(ptr ==
                result.value()); // NOLINT(bugprone-unchecked-optional-access)

        // NOLINTNEXTLINE normally Qt takes ownership of the menu and deletes it
        delete ptr->menu();
    }

    SECTION("non existing menu containers are received as empty optional")
    {
        const auto* firstInsertion =
            registry.createMenu(HierarchicalId("MainMenu")("File"));

        auto nonExistentMenu =
            registry.getMenuContainer(HierarchicalId("MainMenu")("Help"));

        REQUIRE(!nonExistentMenu.has_value());

        // NOLINTNEXTLINE normally Qt takes ownership of the menu and deletes it
        delete firstInsertion->menu();
    }
}

TEST_CASE("An unregistered action can be registered again with its shortcut")
{
    MockSettings settings;
    ActionRegistry registry{settings, std::make_shared<NullLogger>()};
    const HierarchicalId id{HierarchicalId("MainMenu")("Plugin")};
    const QKeySequence userShortcut{"F6"};
    auto first = std::make_unique<QAction>("Plugin", nullptr);
    registry.registerAction(first.get(), id);
    registry.modifyShortcutsForAction(id, {userShortcut});

    registry.unregisterAction(id);
    const bool removed = !registry.actions().contains(id);
    auto second        = std::make_unique<QAction>("Plugin", nullptr);
    registry.registerAction(second.get(), id);

    REQUIRE(removed);
    REQUIRE(registry.action(id) == second.get());
    REQUIRE(second->shortcut() == userShortcut);
}
