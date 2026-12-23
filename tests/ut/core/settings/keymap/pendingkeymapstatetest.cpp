#include <memory>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <QKeySequence>
#include <QList>

#include <aide/hierarchicalid.hpp>

#include "actions/actionregistry.hpp"
#include "mocksettings.hpp"
#include "nulllogger.hpp"
#include "settings/keymap/pendingkeymapstate.hpp"

using aide::ActionRegistry;
using aide::HierarchicalId;
using aide::core::PendingKeymapState;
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

TEST_CASE("A new PendingKeymapState with no actions")
{
    const RegistryFixture fixture;
    const PendingKeymapState state(fixture.registry);

    SECTION("is not dirty")
    {
        REQUIRE_FALSE(state.isAnyDirty());
    }
}

TEST_CASE("PendingKeymapState with one registered action")
{
    const auto saveId = HierarchicalId("file")("save");

    const RegistryFixture fixture;
    fixture.addAction(saveId, {QKeySequence("Ctrl+S")});

    PendingKeymapState state(fixture.registry);

    SECTION("is not dirty initially")
    {
        REQUIRE_FALSE(state.isDirty(saveId));
        REQUIRE_FALSE(state.isAnyDirty());
    }

    SECTION("returns baseline shortcut as pending before any edit")
    {
        REQUIRE(state.pendingShortcuts(saveId) ==
                QList<QKeySequence>{QKeySequence("Ctrl+S")});
    }

    SECTION("becomes dirty after setPendingShortcuts")
    {
        state.setPendingShortcuts(saveId, {QKeySequence("Ctrl+W")});

        REQUIRE(state.isDirty(saveId));
        REQUIRE(state.isAnyDirty());
    }

    SECTION("pending shortcut reflects the new value after edit")
    {
        state.setPendingShortcuts(saveId, {QKeySequence("Ctrl+W")});

        REQUIRE(state.pendingShortcuts(saveId) ==
                QList<QKeySequence>{QKeySequence("Ctrl+W")});
    }

    SECTION("revertAction makes it clean again")
    {
        state.setPendingShortcuts(saveId, {QKeySequence("Ctrl+W")});
        state.revertAction(saveId);

        REQUIRE_FALSE(state.isDirty(saveId));
        REQUIRE(state.pendingShortcuts(saveId) ==
                QList<QKeySequence>{QKeySequence("Ctrl+S")});
    }

    SECTION("reset makes it clean again after edit")
    {
        state.setPendingShortcuts(saveId, {QKeySequence("Ctrl+W")});
        state.reset();

        REQUIRE_FALSE(state.isAnyDirty());
    }

    SECTION("commitToRegistry writes dirty entries and clears dirty flag")
    {
        state.setPendingShortcuts(saveId, {QKeySequence("Ctrl+W")});
        REQUIRE(state.isAnyDirty());

        state.commitToRegistry();

        REQUIRE_FALSE(state.isAnyDirty());
        REQUIRE(fixture.currentShortcuts(saveId) ==
                QList<QKeySequence>{QKeySequence("Ctrl+W")});
    }

    SECTION("commitToRegistry does not write clean entries")
    {
        state.commitToRegistry();

        REQUIRE(fixture.currentShortcuts(saveId).isEmpty());
    }

    SECTION("pendingShortcuts returns empty list for an unregistered id")
    {
        const auto unknownId = HierarchicalId("unknown")("action");

        REQUIRE(state.pendingShortcuts(unknownId).isEmpty());
    }
}
