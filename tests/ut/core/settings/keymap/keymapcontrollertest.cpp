#include <memory>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <QKeySequence>
#include <QList>

#include <aide/hierarchicalid.hpp>

#include "actions/actionregistry.hpp"
#include "mocksettings.hpp"
#include "nulllogger.hpp"
#include "settings/keymap/keymapcontroller.hpp"

using aide::ActionRegistry;
using aide::HierarchicalId;
using aide::core::KeymapController;
using aide::test::MockSettings;
using aide::test::NullLogger;

namespace
{
    // The registry keeps a reference to the settings, so both live together.
    struct RegistryFixture
    {
        MockSettings settings;
        std::shared_ptr<ActionRegistry> registry{
            std::make_shared<ActionRegistry>(settings,
                                             std::make_shared<NullLogger>())};

        void addAction(
            const HierarchicalId& id,
            const std::vector<QKeySequence>& defaultSequences = {}) const
        {
            registry->registerAction(nullptr, id, defaultSequences);
        }

        [[nodiscard]] QList<QKeySequence> currentShortcuts(
            const HierarchicalId& id) const
        {
            return registry->actions().at(id).keySequences;
        }
    };
} // namespace

TEST_CASE("A new KeymapController with no actions registered")
{
    const RegistryFixture fixture;
    const KeymapController controller(fixture.registry);

    SECTION("is not modified")
    {
        REQUIRE_FALSE(controller.isModified());
    }

    SECTION("exposes a non-null tree model")
    {
        REQUIRE(controller.treeModel() != nullptr);
    }
}

TEST_CASE("KeymapController with one registered action")
{
    const auto saveId = HierarchicalId("file")("save");

    const RegistryFixture fixture;
    fixture.addAction(saveId, {QKeySequence("Ctrl+S")});

    KeymapController controller(fixture.registry);

    SECTION("is not modified before any change")
    {
        REQUIRE_FALSE(controller.isModified());
    }

    SECTION("becomes modified after setPendingShortcuts")
    {
        controller.setPendingShortcuts(saveId, {QKeySequence("Ctrl+W")});

        REQUIRE(controller.isModified());
    }

    SECTION("pendingShortcuts returns what was set")
    {
        controller.setPendingShortcuts(saveId, {QKeySequence("Ctrl+W")});

        REQUIRE(controller.pendingShortcuts(saveId) ==
                QList<QKeySequence>{QKeySequence("Ctrl+W")});
    }

    SECTION("revertAction removes the pending change and restores clean state")
    {
        controller.setPendingShortcuts(saveId, {QKeySequence("Ctrl+W")});
        REQUIRE(controller.isModified());

        controller.revertAction(saveId);

        REQUIRE_FALSE(controller.isModified());
    }

    SECTION("apply commits the pending shortcut to the registry")
    {
        controller.setPendingShortcuts(saveId, {QKeySequence("Ctrl+W")});
        controller.apply();

        REQUIRE(fixture.currentShortcuts(saveId) ==
                QList<QKeySequence>{QKeySequence("Ctrl+W")});
    }

    SECTION("apply clears the modified state")
    {
        controller.setPendingShortcuts(saveId, {QKeySequence("Ctrl+W")});
        controller.apply();

        REQUIRE_FALSE(controller.isModified());
    }

    SECTION("reset discards pending change and clears modified state")
    {
        controller.setPendingShortcuts(saveId, {QKeySequence("Ctrl+W")});
        controller.reset();

        REQUIRE_FALSE(controller.isModified());
    }

    SECTION("reset does not commit the pending shortcut to the registry")
    {
        controller.setPendingShortcuts(saveId, {QKeySequence("Ctrl+W")});
        controller.reset();

        REQUIRE(fixture.currentShortcuts(saveId).isEmpty());
    }
}
