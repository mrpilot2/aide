#include <memory>
#include <tuple>
#include <utility>

#include <catch2/catch_test_macros.hpp>

#include <QPointer>
#include <QWidget>

#include <aide/pluginid.hpp>
#include <aide/pluginrecord.hpp>

#include "inmemorypluginloader.hpp"
#include "plugincontextfixture.hpp"

using aide::PluginContext;
using aide::PluginId;
using aide::PluginStartResult;
using aide::PluginState;
using aide::test::InMemoryPlugin;
using aide::test::PluginContextFixture;

namespace
{
    // com.acme.a may set the central widget; the client has set its own.
    struct CentralWidgetFixture : PluginContextFixture
    {
        CentralWidgetFixture()
        {
            rules.centralWidgetPlugin = PluginId{"com.acme.a"};
            centralWidgetHost.setCentralWidget(clientWidget);
        }

        QPointer<QWidget> clientWidget{new QWidget};
    };
} // namespace

TEST_CASE_METHOD(CentralWidgetFixture,
                 "The plugin the client named sets the central widget",
                 "[Plugins][PluginContext]")
{
    run();
    auto* widget = new QWidget;

    REQUIRE(context->setCentralWidget(widget));

    REQUIRE(centralWidgetHost.centralWidget() == widget);
    REQUIRE_FALSE(clientWidget.isNull());
    REQUIRE_FALSE(logger->hasErrorMentioning("com.acme.a"));
}

TEST_CASE_METHOD(CentralWidgetFixture,
                 "The plugin that sets the central widget is required",
                 "[Plugins][PluginContext]")
{
    run();

    REQUIRE(record(*manager, "com.acme.a").required);
}

TEST_CASE_METHOD(CentralWidgetFixture,
                 "A plugin's central widget is deleted after stop(), before "
                 "the plugin is destroyed, and the client's is shown again",
                 "[Plugins][PluginContext]")
{
    QPointer<QWidget> widget;
    bool deletedWhenDestroyed{false};
    InMemoryPlugin plugin;
    plugin.onDestroy = [&] {
        deletedWhenDestroyed =
            widget.isNull() &&
            centralWidgetHost.centralWidget() == clientWidget.data();
    };
    run(
        [&widget](PluginContext& given) {
            widget = new QWidget;
            given.setCentralWidget(widget);
        },
        plugin);

    manager->stopPlugins();

    REQUIRE(deletedWhenDestroyed);
}

TEST_CASE_METHOD(CentralWidgetFixture,
                 "Another plugin can't set the central widget",
                 "[Plugins][PluginContext]")
{
    PluginContext* other{nullptr};
    InMemoryPlugin plugin;
    plugin.onStart = [&other](PluginContext& given) {
        other = &given;
        return PluginStartResult::success();
    };
    loader.addPlugin("/plugins", "com.acme.b", std::move(plugin));
    run();
    const auto widget = std::make_unique<QWidget>();

    REQUIRE_FALSE(other->setCentralWidget(widget.get()));

    REQUIRE(centralWidgetHost.centralWidget() == clientWidget.data());
    REQUIRE(widget->parent() == nullptr);
    REQUIRE(logger->hasErrorMentioning("com.acme.b"));
}

TEST_CASE("Without a named plugin, no plugin can set the central widget",
          "[Plugins][PluginContext]")
{
    PluginContextFixture fixture;
    fixture.run();
    const auto widget = std::make_unique<QWidget>();

    REQUIRE_FALSE(fixture.context->setCentralWidget(widget.get()));

    REQUIRE(fixture.centralWidgetHost.centralWidget() == nullptr);
    REQUIRE(fixture.logger->hasErrorMentioning("setCentralWidgetPlugin"));
}

TEST_CASE_METHOD(CentralWidgetFixture,
                 "A plugin's new central widget deletes its previous one "
                 "right away",
                 "[Plugins][PluginContext]")
{
    run();
    const QPointer<QWidget> first{new QWidget};
    context->setCentralWidget(first);
    auto* second = new QWidget;

    REQUIRE(context->setCentralWidget(second));

    REQUIRE(first.isNull());
    REQUIRE(centralWidgetHost.centralWidget() == second);

    manager->stopPlugins();

    REQUIRE(centralWidgetHost.centralWidget() == clientWidget.data());
}

TEST_CASE_METHOD(CentralWidgetFixture,
                 "A plugin that sets no central widget shows the client's "
                 "again",
                 "[Plugins][PluginContext]")
{
    run();
    const QPointer<QWidget> widget{new QWidget};
    context->setCentralWidget(widget);

    REQUIRE(context->setCentralWidget(nullptr));

    REQUIRE(widget.isNull());
    REQUIRE(centralWidgetHost.centralWidget() == clientWidget.data());
}

TEST_CASE_METHOD(CentralWidgetFixture,
                 "A central widget the client sets while the plugin runs "
                 "stays after it stopped",
                 "[Plugins][PluginContext]")
{
    run();
    context->setCentralWidget(new QWidget);
    auto* newClientWidget = new QWidget;
    centralWidgetHost.setCentralWidget(newClientWidget);

    manager->stopPlugins();

    REQUIRE(centralWidgetHost.centralWidget() == newClientWidget);
    REQUIRE(clientWidget.isNull());
}

TEST_CASE_METHOD(CentralWidgetFixture,
                 "A plugin whose start() fails leaves the client's central "
                 "widget",
                 "[Plugins][PluginContext]")
{
    QPointer<QWidget> widget;
    InMemoryPlugin plugin;
    plugin.onStart = [&widget](PluginContext& given) {
        widget = new QWidget;
        given.setCentralWidget(widget);
        return PluginStartResult::failure("No licence");
    };
    loader.addPlugin("/plugins", "com.acme.a", std::move(plugin));
    manager = createManager();

    std::ignore = manager->startPlugins();

    REQUIRE(record(*manager, "com.acme.a").state == PluginState::Failed);
    REQUIRE(widget.isNull());
    REQUIRE(centralWidgetHost.centralWidget() == clientWidget.data());
}

TEST_CASE("A malformed central widget plugin is ignored",
          "[Plugins][PluginContext]")
{
    PluginContextFixture fixture;
    fixture.rules.centralWidgetPlugin = PluginId{"not an id"};

    const auto manager = fixture.createManager();

    REQUIRE(fixture.logger->hasWarningMentioning("setCentralWidgetPlugin"));
    REQUIRE(manager->plugins().empty());
}
