#include <functional>
#include <memory>

#include <catch2/catch_test_macros.hpp>

#include <QAbstractItemModel>

#include <aide/hierarchicalid.hpp>
#include <aide/settings/settingspageregistry.hpp>

#include "mocksettings.hpp"
#include "mocksettingsdialog.hpp"
#include "mocksettingspage.hpp"
#include "nulllogger.hpp"
#include "settings/showsettingsdialog.hpp"

using aide::HierarchicalId;
using aide::core::SettingsPageRegistry;
using aide::core::ShowSettingsDialog;
using aide::test::MockSettings;
using aide::test::MockSettingsDialog;
using aide::test::MockSettingsPage;
using aide::test::NullLogger;

namespace
{
    struct Fixture
    {
        std::shared_ptr<MockSettingsDialog> view{
            std::make_shared<MockSettingsDialog>()};
        MockSettings settings;
        SettingsPageRegistry registry;
        ShowSettingsDialog useCase{view, registry, settings,
                                   std::make_shared<NullLogger>()};

        std::shared_ptr<MockSettingsPage> addPage(const char* group)
        {
            auto page =
                std::make_shared<MockSettingsPage>(HierarchicalId(group));
            registry.addPage(page);
            return page;
        }

        [[nodiscard]] int topLevelRows() const
        {
            return view->treeModel()->rowCount();
        }

        [[nodiscard]] QString topLevelName(int row) const
        {
            const auto* model = view->treeModel();
            return model->data(model->index(row, 0)).toString();
        }

        void select(int row) const
        {
            view->setSelectedGroupIndex(view->treeModel()->index(row, 0));
        }
    };
} // namespace

TEST_CASE("An open settings dialog shows a page added while it is open")
{
    Fixture fix;
    fix.addPage("Alpha");

    int rowsWhileOpen = 0;
    QString addedName;
    fix.view->simulateWhileOpen([&fix, &rowsWhileOpen, &addedName] {
        fix.addPage("Beta");
        rowsWhileOpen = fix.topLevelRows();
        addedName     = fix.topLevelName(1);
    });

    fix.useCase.showSettingsDialog();

    REQUIRE(rowsWhileOpen == 2);
    REQUIRE(addedName == "Beta");
}

TEST_CASE("An open settings dialog resets a page added while it is open")
{
    Fixture fix;
    fix.addPage("Alpha");

    std::shared_ptr<MockSettingsPage> added;
    fix.view->simulateWhileOpen(
        [&fix, &added] { added = fix.addPage("Beta"); });

    fix.useCase.showSettingsDialog();

    REQUIRE(added->wasResetCalled());
}

TEST_CASE("An open settings dialog drops a page removed while it is open")
{
    Fixture fix;
    fix.addPage("Alpha");
    fix.addPage("Beta");

    int rowsWhileOpen = 0;
    QString remainingName;
    fix.view->simulateWhileOpen([&fix, &rowsWhileOpen, &remainingName] {
        fix.registry.removePage(HierarchicalId("Alpha"));
        rowsWhileOpen = fix.topLevelRows();
        remainingName = fix.topLevelName(0);
    });

    fix.useCase.showSettingsDialog();

    REQUIRE(rowsWhileOpen == 1);
    REQUIRE(remainingName == "Beta");
}

TEST_CASE("Removing the selected page selects the following page")
{
    Fixture fix;
    fix.view->forwardSelectionTo(fix.useCase);
    fix.addPage("Alpha");
    fix.addPage("Beta");
    const auto gamma = fix.addPage("Gamma");

    QWidget* shownWidget = nullptr;
    fix.view->simulateWhileOpen([&fix, &shownWidget] {
        fix.select(1);
        fix.registry.removePage(HierarchicalId("Beta"));
        shownWidget = fix.view->currentlyShownWidget();
    });

    fix.useCase.showSettingsDialog();

    REQUIRE(fix.view->displayName() == "Gamma");
    REQUIRE(shownWidget == gamma->widget());
}

TEST_CASE("Removing the selected last page selects the preceding page")
{
    Fixture fix;
    fix.view->forwardSelectionTo(fix.useCase);
    fix.addPage("Alpha");
    const auto beta = fix.addPage("Beta");
    fix.addPage("Gamma");

    QWidget* shownWidget = nullptr;
    fix.view->simulateWhileOpen([&fix, &shownWidget] {
        fix.select(2);
        fix.registry.removePage(HierarchicalId("Gamma"));
        shownWidget = fix.view->currentlyShownWidget();
    });

    fix.useCase.showSettingsDialog();

    REQUIRE(fix.view->displayName() == "Beta");
    REQUIRE(shownWidget == beta->widget());
}

TEST_CASE("Removing a page that is not selected keeps the selection")
{
    Fixture fix;
    fix.view->forwardSelectionTo(fix.useCase);
    fix.addPage("Alpha");
    const auto beta = fix.addPage("Beta");

    QWidget* shownWidget = nullptr;
    fix.view->simulateWhileOpen([&fix, &shownWidget] {
        fix.select(1);
        fix.registry.removePage(HierarchicalId("Alpha"));
        shownWidget = fix.view->currentlyShownWidget();
    });

    fix.useCase.showSettingsDialog();

    REQUIRE(fix.view->displayName() == "Beta");
    REQUIRE(shownWidget == beta->widget());
}

TEST_CASE("Removing the only page leaves the open dialog empty")
{
    Fixture fix;
    fix.view->forwardSelectionTo(fix.useCase);
    fix.addPage("Alpha");

    QWidget* shownWidget = nullptr;
    fix.view->simulateWhileOpen([&fix, &shownWidget] {
        fix.select(0);
        fix.registry.removePage(HierarchicalId("Alpha"));
        shownWidget = fix.view->currentlyShownWidget();
    });

    fix.useCase.showSettingsDialog();

    REQUIRE(shownWidget == nullptr);
}

TEST_CASE("Removing the only modified page disables the Apply button")
{
    Fixture fix;
    fix.view->forwardSelectionTo(fix.useCase);
    fix.addPage("Alpha");
    const auto beta = fix.addPage("Beta");

    bool applyEnabledAfterRemoval = true;
    fix.view->simulateWhileOpen([&fix, &beta, &applyEnabledAfterRemoval] {
        fix.select(0);
        beta->simulateModified(true);
        fix.useCase.anyGuiElementHasChanged();
        REQUIRE(fix.view->isApplyButtonEnabled());

        fix.registry.removePage(HierarchicalId("Beta"));
        applyEnabledAfterRemoval = fix.view->isApplyButtonEnabled();
    });

    fix.useCase.showSettingsDialog();

    REQUIRE_FALSE(applyEnabledAfterRemoval);
}

TEST_CASE("Removing a page during Apply skips the removed page")
{
    Fixture fix;
    auto& registry    = fix.registry;
    const auto first  = fix.addPage("First");
    const auto second = fix.addPage("Second");
    first->setApplyHook([&registry] {
        registry.removePage(HierarchicalId("First"));
        registry.removePage(HierarchicalId("Second"));
    });

    fix.view->simulateWhileOpen([&fix, &first, &second] {
        first->simulateModified(true);
        second->simulateModified(true);
        fix.useCase.applyModifiedSettingsPages();
    });

    fix.useCase.showSettingsDialog();

    REQUIRE(first->wasApplyCalled());
    REQUIRE_FALSE(second->wasApplyCalled());
    REQUIRE(registry.settingsPages().empty());
}

TEST_CASE("Removing a page during OK skips the removed page")
{
    Fixture fix;
    auto& registry    = fix.registry;
    const auto first  = fix.addPage("First");
    const auto second = fix.addPage("Second");
    const auto third  = fix.addPage("Third");
    first->setApplyHook(
        [&registry] { registry.removePage(HierarchicalId("Second")); });

    fix.view->simulateUserAcceptsDialog(true);
    fix.view->simulateWhileOpen([&first, &second, &third] {
        first->simulateModified(true);
        second->simulateModified(true);
        third->simulateModified(true);
    });

    fix.useCase.showSettingsDialog();

    REQUIRE(first->wasApplyCalled());
    REQUIRE_FALSE(second->wasApplyCalled());
    REQUIRE(third->wasApplyCalled());
}

TEST_CASE("The Plugins page is applied after every other page")
{
    Fixture fix;
    auto& registry           = fix.registry;
    const auto pluginsPage   = fix.addPage("Plugins");
    const auto pluginOwnPage = fix.addPage("Models");
    bool ownPageAppliedFirst{false};
    // Disabling the plugin removes its page.
    pluginsPage->setApplyHook(
        [&registry, &pluginOwnPage, &ownPageAppliedFirst] {
            ownPageAppliedFirst = pluginOwnPage->wasApplyCalled();
            registry.removePage(HierarchicalId("Models"));
        });

    fix.view->simulateUserAcceptsDialog(true);
    fix.view->simulateWhileOpen([&pluginsPage, &pluginOwnPage] {
        pluginsPage->simulateModified(true);
        pluginOwnPage->simulateModified(true);
    });

    fix.useCase.showSettingsDialog();

    REQUIRE(pluginsPage->wasApplyCalled());
    REQUIRE(ownPageAppliedFirst);
}

TEST_CASE("A closed settings dialog releases the selected page when removed")
{
    Fixture fix;
    fix.view->forwardSelectionTo(fix.useCase);
    const auto alpha = fix.addPage("Alpha");
    fix.view->simulateWhileOpen([&fix] { fix.select(0); });
    fix.useCase.showSettingsDialog();
    REQUIRE(fix.view->currentlyShownWidget() == alpha->widget());

    fix.registry.removePage(HierarchicalId("Alpha"));

    REQUIRE(fix.view->currentlyShownWidget() == nullptr);
}

TEST_CASE("A closed settings dialog shows pages changed since it was open")
{
    Fixture fix;
    fix.addPage("Alpha");
    fix.useCase.showSettingsDialog();

    fix.registry.removePage(HierarchicalId("Alpha"));
    fix.addPage("Beta");

    QString onlyName;
    int rows = 0;
    fix.view->simulateWhileOpen([&fix, &onlyName, &rows] {
        rows     = fix.topLevelRows();
        onlyName = fix.topLevelName(0);
    });
    fix.useCase.showSettingsDialog();

    REQUIRE(rows == 1);
    REQUIRE(onlyName == "Beta");
}
