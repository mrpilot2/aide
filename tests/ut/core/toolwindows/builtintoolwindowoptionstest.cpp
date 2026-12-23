#include <utility>

#include <catch2/catch_test_macros.hpp>

#include <QKeySequence>

#include <aide/builtintoolwindows.hpp>
#include <aide/helptopicid.hpp>
#include <aide/hierarchicalid.hpp>
#include <aide/toolwindowdescriptor.hpp>

using aide::BuiltInToolWindowOptions;
using aide::HierarchicalId;
using aide::ToolWindowAnchor;
using aide::ToolWindowDescriptor;
using aide::ToolWindowSplit;

namespace
{
    constexpr int builtInSize{300};
    constexpr int clientSize{120};
    constexpr int otherSize{480};

    // A built-in's own defaults, which unset options must keep.
    ToolWindowDescriptor builtIn()
    {
        return ToolWindowDescriptor{HierarchicalId("BuiltIn"), "Built-in"}
            .setDefaultPlace(ToolWindowAnchor::Right, ToolWindowSplit::Primary)
            .setInitiallyVisible(true)
            .setInitialSize(builtInSize)
            .setDefaultShortcut(QKeySequence(Qt::ALT | Qt::Key_9))
            .setHelpTopic(aide::HelpTopicId{"built-in"});
    }

    BuiltInToolWindowOptions clientOptions()
    {
        return BuiltInToolWindowOptions{}
            .setDefaultPlace(ToolWindowAnchor::Bottom,
                             ToolWindowSplit::Secondary)
            .setInitiallyVisible(false)
            .setInitialSize(clientSize)
            .setDefaultShortcut(QKeySequence(Qt::ALT | Qt::Key_2));
    }

    void requireClientValues(const ToolWindowDescriptor& descriptor)
    {
        REQUIRE(descriptor.defaultAnchor() == ToolWindowAnchor::Bottom);
        REQUIRE(descriptor.defaultSplit() == ToolWindowSplit::Secondary);
        REQUIRE_FALSE(descriptor.isInitiallyVisible());
        REQUIRE(descriptor.initialSize() == clientSize);
        REQUIRE(descriptor.defaultShortcut() ==
                QKeySequence(Qt::ALT | Qt::Key_2));
    }
} // namespace

TEST_CASE("Unset built-in Tool Window options keep the built-in's defaults",
          "[BuiltInToolWindowOptions]")
{
    const auto descriptor = BuiltInToolWindowOptions{}.applyTo(builtIn());

    REQUIRE(descriptor.defaultAnchor() == ToolWindowAnchor::Right);
    REQUIRE(descriptor.defaultSplit() == ToolWindowSplit::Primary);
    REQUIRE(descriptor.isInitiallyVisible());
    REQUIRE(descriptor.initialSize() == builtInSize);
    REQUIRE(descriptor.defaultShortcut() == QKeySequence(Qt::ALT | Qt::Key_9));
}

TEST_CASE("Set built-in Tool Window options override the built-in's defaults",
          "[BuiltInToolWindowOptions]")
{
    requireClientValues(clientOptions().applyTo(builtIn()));
}

TEST_CASE("Built-in Tool Window options keep the ID, title and Help Topic",
          "[BuiltInToolWindowOptions]")
{
    const auto descriptor = clientOptions().applyTo(builtIn());

    REQUIRE(descriptor.id() == HierarchicalId("BuiltIn"));
    REQUIRE(descriptor.title() == "Built-in");
    REQUIRE(descriptor.helpTopic() == aide::HelpTopicId{"built-in"});
}

TEST_CASE("A copy of built-in Tool Window options is independent",
          "[BuiltInToolWindowOptions]")
{
    auto original = clientOptions();
    const BuiltInToolWindowOptions copy{original};
    BuiltInToolWindowOptions assigned;
    assigned = original;

    original.setInitialSize(otherSize);

    requireClientValues(copy.applyTo(builtIn()));
    requireClientValues(assigned.applyTo(builtIn()));
    REQUIRE(original.applyTo(builtIn()).initialSize() == otherSize);
}

TEST_CASE("Moved built-in Tool Window options keep their values",
          "[BuiltInToolWindowOptions]")
{
    auto source = clientOptions();
    const BuiltInToolWindowOptions moved{std::move(source)};
    requireClientValues(moved.applyTo(builtIn()));

    auto other = clientOptions();
    BuiltInToolWindowOptions assigned;
    assigned = std::move(other);
    requireClientValues(assigned.applyTo(builtIn()));
}
