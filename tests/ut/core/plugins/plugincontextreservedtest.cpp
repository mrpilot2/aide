#include <catch2/catch_test_macros.hpp>

#include <QString>

#include <aide/actionregistryinterface.hpp>
#include <aide/appearancemanager.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/mainwindowinterface.hpp>
#include <aide/notificationmanagerinterface.hpp>
#include <aide/plugincontext.hpp>
#include <aide/toolwindowmanagerinterface.hpp>

using aide::HierarchicalId;
using aide::PluginContext;

// What only the client and the user may do is not on the Plugin Context. Each
// concept is true if a plugin could do it through the context.
namespace
{
    template <typename Context>
    concept canReplaceCentralWidget = requires(Context& context) {
        context.banners().setCentralWidget(nullptr);
    };

    template <typename Context>
    concept canSwitchTheme = requires(Context& context) {
        context.appearance().applyAppearance(QString{}, QString{}, 0);
    };

    template <typename Context>
    concept canSwitchFont = requires(Context& context) {
        context.appearance().applyFont(QString{}, 0);
    };

    template <typename Context>
    concept canChangeShortcuts = requires(Context& context) {
        context.actions().modifyShortcutsForAction(HierarchicalId("a"), {});
    };

    template <typename Context>
    concept canSetDoNotDisturb = requires(Context& context) {
        context.notifications().setDoNotDisturb(true);
    };

    template <typename Context>
    concept canClearNotificationLog =
        requires(Context& context) { context.notifications().clearAll(); };

    template <typename Context>
    concept canApplyLayouts = requires(Context& context) {
        context.toolWindows().applyLayout(QString{});
    };

    template <typename Context>
    concept canEditLayouts = requires(Context& context) {
        context.toolWindows().saveLayoutAs(QString{});
    };
    // The client's full interfaces, which can do it all.
    struct ClientInterfaces
    {
        aide::core::MainWindowInterface& banners();
        aide::AppearanceManager& appearance();
        aide::ActionRegistryInterface& actions();
        aide::NotificationManagerInterface& notifications();
        aide::ToolWindowManagerInterface& toolWindows();
    };
} // namespace

TEST_CASE("The client's interfaces can do what is reserved for the client",
          "[Plugins][PluginContext]")
{
    STATIC_REQUIRE(canReplaceCentralWidget<ClientInterfaces>);
    STATIC_REQUIRE(canSwitchTheme<ClientInterfaces>);
    STATIC_REQUIRE(canSwitchFont<ClientInterfaces>);
    STATIC_REQUIRE(canChangeShortcuts<ClientInterfaces>);
    STATIC_REQUIRE(canSetDoNotDisturb<ClientInterfaces>);
    STATIC_REQUIRE(canClearNotificationLog<ClientInterfaces>);
    STATIC_REQUIRE(canApplyLayouts<ClientInterfaces>);
    STATIC_REQUIRE(canEditLayouts<ClientInterfaces>);
}

TEST_CASE("The Plugin Context leaves out what is reserved for the client",
          "[Plugins][PluginContext]")
{
    STATIC_REQUIRE_FALSE(canReplaceCentralWidget<PluginContext>);
    STATIC_REQUIRE_FALSE(canSwitchTheme<PluginContext>);
    STATIC_REQUIRE_FALSE(canSwitchFont<PluginContext>);
    STATIC_REQUIRE_FALSE(canChangeShortcuts<PluginContext>);
    STATIC_REQUIRE_FALSE(canSetDoNotDisturb<PluginContext>);
    STATIC_REQUIRE_FALSE(canClearNotificationLog<PluginContext>);
    STATIC_REQUIRE_FALSE(canApplyLayouts<PluginContext>);
    STATIC_REQUIRE_FALSE(canEditLayouts<PluginContext>);
}
