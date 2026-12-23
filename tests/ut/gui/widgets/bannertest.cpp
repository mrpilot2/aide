#include <algorithm>
#include <memory>

#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QSignalSpy>
#include <QToolButton>
#include <QWidget>

#include <aide/appearancemanager.hpp>
#include <aide/gui/widgets/banner.hpp>
#include <aide/notificationaction.hpp>
#include <aide/notificationtype.hpp>

#include "mocksettings.hpp"

using aide::AppearanceManager;
using aide::NotificationAction;
using aide::NotificationType;
using aide::test::MockSettings;
using aide::widgets::Banner;

namespace
{
    constexpr int BANNER_WIDTH{400};
    constexpr int BANNER_HEIGHT{60};
} // namespace

TEST_CASE("A Banner can be constructed for each notification type", "[Banner]")
{
    for (auto type : {NotificationType::Information, NotificationType::Success,
                      NotificationType::Warning, NotificationType::Error}) {
        Banner banner(type, "Something happened");
        banner.resize(BANNER_WIDTH, BANNER_HEIGHT);
        banner.show();
        banner.repaint();
        QApplication::processEvents();
    }
}

TEST_CASE("A Banner", "[Banner]")
{
    SECTION("is closable by default")
    {
        const Banner banner(NotificationType::Information, "Message");

        const auto* closeButton = banner.findChild<QToolButton*>();
        REQUIRE(closeButton != nullptr);
    }

    SECTION("setClosable(false) hides the close button")
    {
        Banner banner(NotificationType::Information, "Message");
        banner.setClosable(false);

        const auto* closeButton = banner.findChild<QToolButton*>();
        REQUIRE(closeButton != nullptr);
        REQUIRE_FALSE(closeButton->isVisible());
    }
}

TEST_CASE("A Banner's close button", "[Banner]")
{
    const Banner banner(NotificationType::Information, "Message");

    const QSignalSpy spy(&banner, &Banner::closed);

    auto* closeButton = banner.findChild<QToolButton*>();
    REQUIRE(closeButton != nullptr);
    closeButton->click();

    REQUIRE(spy.count() == 1);
}

TEST_CASE("A Banner's action", "[Banner]")
{
    Banner banner(NotificationType::Information, "Message");

    bool handlerCalled = false;
    banner.addAction(
        NotificationAction{.title = "Undo", .handler = [&handlerCalled]() {
                               handlerCalled = true;
                           }});

    const auto buttons = banner.findChildren<QToolButton*>();
    REQUIRE(buttons.size() == 2);

    const auto actionButtonIt = std::ranges::find_if(
        buttons,
        [](const QToolButton* button) { return button->text() == "Undo"; });
    REQUIRE(actionButtonIt != buttons.cend());

    (*actionButtonIt)->click();

    REQUIRE(handlerCalled);
}

namespace
{
    [[nodiscard]] bool hasNoLocalStyleSheet(const QWidget& widget)
    {
        const auto children = widget.findChildren<QWidget*>();
        return widget.styleSheet().isEmpty() &&
               std::ranges::all_of(children, [](const QWidget* child) {
                   return child->styleSheet().isEmpty();
               });
    }

    [[nodiscard]] QToolButton* findButton(const QWidget& parent,
                                          const QString& text)
    {
        const auto buttons = parent.findChildren<QToolButton*>();
        const auto it =
            std::ranges::find_if(buttons, [&text](const QToolButton* button) {
                return button->text() == text;
            });
        return it != buttons.cend() ? *it : nullptr;
    }
} // namespace

TEST_CASE("A Banner sets no local style sheet", "[Banner]")
{
    for (auto type : {NotificationType::Information, NotificationType::Success,
                      NotificationType::Warning, NotificationType::Error}) {
        Banner banner(type, "Message");
        banner.addAction(NotificationAction{.title = "Undo", .handler = {}});

        REQUIRE(hasNoLocalStyleSheet(banner));
    }
}

TEST_CASE("A Banner's action is a link-style button", "[Banner]")
{
    Banner banner(NotificationType::Information, "Message");
    banner.addAction(NotificationAction{.title = "Undo", .handler = {}});

    const auto* actionButton = findButton(banner, "Undo");
    REQUIRE(actionButton != nullptr);
    REQUIRE(actionButton->property("aideRole").toString() == "link");
}

TEST_CASE(
    "A Banner's action link takes the accent colour from the "
    "application style sheet",
    "[Banner]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    manager.applyAppearance("Light", QApplication::font().family(),
                            QApplication::font().pointSize());

    Banner banner(NotificationType::Information, "Message");
    banner.addAction(NotificationAction{.title = "Undo", .handler = {}});
    auto* actionButton = findButton(banner, "Undo");
    REQUIRE(actionButton != nullptr);
    actionButton->ensurePolished();

    REQUIRE(actionButton->palette().color(QPalette::ButtonText) ==
            QApplication::palette().color(QPalette::Link));
}

namespace
{
    // Colour of the Banner's severity stripe as Qt paints it.
    [[nodiscard]] QColor stripeColor(NotificationType type)
    {
        Banner banner(type, "Message");
        banner.resize(BANNER_WIDTH, BANNER_HEIGHT);
        banner.show();
        QApplication::processEvents();

        auto* stripe = banner.findChild<QWidget*>("aideSeverityStripe");
        REQUIRE(stripe != nullptr);
        const auto image = stripe->grab().toImage();
        return image.pixelColor(image.width() / 2, image.height() / 2);
    }
} // namespace

TEST_CASE(
    "A Banner's stripe is painted in the active Theme's severity Design Token",
    "[Banner]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    for (const auto* themeName : {"Light", "Dark"}) {
        manager.applyAppearance(themeName, QApplication::font().family(),
                                QApplication::font().pointSize());

        for (auto type :
             {NotificationType::Information, NotificationType::Success,
              NotificationType::Warning, NotificationType::Error}) {
            REQUIRE(stripeColor(type) == manager.severityColor(type));
        }
    }
}
