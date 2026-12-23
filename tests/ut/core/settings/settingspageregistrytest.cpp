#include <catch2/catch_test_macros.hpp>

#include <QSignalSpy>

#include <aide/hierarchicalid.hpp>
#include <aide/settings/settingspageregistry.hpp>

#include "mocksettingspage.hpp"

using aide::HierarchicalId;
using aide::core::SettingsPagePtr;
using aide::core::SettingsPageRegistry;
using aide::test::MockSettingsPage;

TEST_CASE("A new settings page registry")
{
    SECTION(" is empty")
    {
        const SettingsPageRegistry registry;
        REQUIRE(registry.settingsPages().empty());
    }
}

TEST_CASE("Any settings page registry")
{
    SettingsPageRegistry registry;

    SECTION(" can store a settings page")
    {
        registry.addPage(std::make_unique<MockSettingsPage>());
        REQUIRE(registry.settingsPages().size() == 1);
    }

    SECTION(" cannot store a settings page with duplicate group")
    {
        registry.addPage(std::make_unique<MockSettingsPage>());

        REQUIRE_THROWS(registry.addPage(std::make_unique<MockSettingsPage>()));
    }

    SECTION(" can remove a settings page by its group")
    {
        registry.addPage(
            std::make_unique<MockSettingsPage>(HierarchicalId("First")));
        registry.addPage(
            std::make_unique<MockSettingsPage>(HierarchicalId("Second")));

        REQUIRE(registry.removePage(HierarchicalId("First")));

        REQUIRE(registry.settingsPages().size() == 1);
        REQUIRE(registry.settingsPages().front()->group() ==
                HierarchicalId("Second"));
    }

    SECTION(" reports that no page was removed for an unknown group")
    {
        registry.addPage(
            std::make_unique<MockSettingsPage>(HierarchicalId("First")));

        REQUIRE_FALSE(registry.removePage(HierarchicalId("Unknown")));
        REQUIRE(registry.settingsPages().size() == 1);
    }

    SECTION(" accepts a page again after its group was removed")
    {
        registry.addPage(std::make_unique<MockSettingsPage>());
        REQUIRE(registry.removePage(MockSettingsPage().group()));

        REQUIRE_NOTHROW(registry.addPage(std::make_unique<MockSettingsPage>()));
    }
}

TEST_CASE("A settings page registry notifies about changed pages")
{
    SettingsPageRegistry registry;
    const QSignalSpy addedSpy(&registry, &SettingsPageRegistry::pageAdded);
    const QSignalSpy removedSpy(&registry, &SettingsPageRegistry::pageRemoved);

    const auto page =
        std::make_shared<MockSettingsPage>(HierarchicalId("First"));

    SECTION(" when a page is added")
    {
        registry.addPage(page);

        REQUIRE(addedSpy.count() == 1);
        REQUIRE(addedSpy.at(0).at(0).value<SettingsPagePtr>() == page);
    }

    SECTION(" when a page is removed")
    {
        registry.addPage(page);
        registry.removePage(HierarchicalId("First"));

        REQUIRE(removedSpy.count() == 1);
        REQUIRE(removedSpy.at(0).at(0).value<SettingsPagePtr>() == page);
    }

    SECTION(" not when removing an unknown group")
    {
        registry.removePage(HierarchicalId("Unknown"));

        REQUIRE(removedSpy.isEmpty());
    }

    SECTION(" not when a duplicate is refused")
    {
        registry.addPage(page);
        REQUIRE_THROWS(registry.addPage(
            std::make_shared<MockSettingsPage>(HierarchicalId("First"))));

        REQUIRE(addedSpy.count() == 1);
    }
}
