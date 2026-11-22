#include <algorithm>
#include <memory>

#include <catch2/catch_test_macros.hpp>

#include <QApplication>
#include <QMenu>
#include <QProgressBar>
#include <QSignalSpy>
#include <QToolButton>
#include <QWidget>

#include <aide/appearancemanager.hpp>
#include <aide/notificationaction.hpp>
#include <aide/notificationtype.hpp>

#include "aide/gui/widgets/notificationballoon.hpp"
#include "mocksettings.hpp"

using aide::AppearanceManager;
using aide::NotificationAction;
using aide::NotificationType;
using aide::test::MockSettings;
using aide::widgets::NotificationBalloon;

namespace
{
    constexpr int BALLOON_HEIGHT{120};
} // namespace

TEST_CASE("A NotificationBalloon can be constructed for each notification type",
          "[NotificationBalloon]")
{
    for (auto type : {NotificationType::Information, NotificationType::Success,
                      NotificationType::Warning, NotificationType::Error}) {
        NotificationBalloon balloon(type, "Title", "Something happened", false);
        balloon.resize(balloon.width(), BALLOON_HEIGHT);
        balloon.show();
        balloon.repaint();
        QApplication::processEvents();
    }
}

TEST_CASE("A transient NotificationBalloon", "[NotificationBalloon]")
{
    SECTION("shows a countdown progress bar")
    {
        const NotificationBalloon balloon(NotificationType::Information,
                                          "Title", "Message", false);

        REQUIRE(balloon.findChild<QProgressBar*>() != nullptr);
    }
}

TEST_CASE("A sticky NotificationBalloon", "[NotificationBalloon]")
{
    SECTION("shows no countdown progress bar")
    {
        const NotificationBalloon balloon(NotificationType::Information,
                                          "Title", "Message", true);

        REQUIRE(balloon.findChild<QProgressBar*>() == nullptr);
    }
}

TEST_CASE("A NotificationBalloon's close button", "[NotificationBalloon]")
{
    const NotificationBalloon balloon(NotificationType::Information, "Title",
                                      "Message", true);

    const QSignalSpy spy(&balloon, &NotificationBalloon::closed);

    auto* closeButton = balloon.findChild<QToolButton*>();
    REQUIRE(closeButton != nullptr);
    closeButton->click();

    REQUIRE(spy.count() == 1);
}

TEST_CASE("Up to two NotificationBalloon actions show as inline buttons",
          "[NotificationBalloon]")
{
    NotificationBalloon balloon(NotificationType::Information, "Title",
                                "Message", true);

    bool firstCalled  = false;
    bool secondCalled = false;
    balloon.addAction(
        NotificationAction{.title = "First", .handler = [&firstCalled]() {
                               firstCalled = true;
                           }});
    balloon.addAction(
        NotificationAction{.title = "Second", .handler = [&secondCalled]() {
                               secondCalled = true;
                           }});

    const auto buttons    = balloon.findChildren<QToolButton*>();
    const auto findByText = [&buttons](const QString& text) {
        return std::ranges::find_if(buttons,
                                    [&text](const QToolButton* button) {
                                        return button->text() == text;
                                    });
    };

    const auto firstIt = findByText("First");
    REQUIRE(firstIt != buttons.cend());
    (*firstIt)->click();
    REQUIRE(firstCalled);

    const auto secondIt = findByText("Second");
    REQUIRE(secondIt != buttons.cend());
    (*secondIt)->click();
    REQUIRE(secondCalled);

    REQUIRE(findByText("More ▾") == buttons.cend());
}

TEST_CASE(
    "A third NotificationBalloon action moves under a More menu instead of "
    "inline",
    "[NotificationBalloon]")
{
    NotificationBalloon balloon(NotificationType::Information, "Title",
                                "Message", true);

    balloon.addAction(NotificationAction{.title = "First", .handler = []() {
                                         }});
    balloon.addAction(NotificationAction{.title = "Second", .handler = []() {
                                         }});

    bool thirdCalled = false;
    balloon.addAction(
        NotificationAction{.title = "Third", .handler = [&thirdCalled]() {
                               thirdCalled = true;
                           }});

    const auto buttons = balloon.findChildren<QToolButton*>();
    const auto moreIt  = std::ranges::find_if(
        buttons,
        [](const QToolButton* button) { return button->text() == "More ▾"; });
    REQUIRE(moreIt != buttons.cend());

    const auto thirdIt = std::ranges::find_if(
        buttons,
        [](const QToolButton* button) { return button->text() == "Third"; });
    REQUIRE(thirdIt == buttons.cend());

    (*moreIt)->menu()->actions().first()->trigger();
    REQUIRE(thirdCalled);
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

    // Colour of the countdown bar's filled chunk as Qt paints it.
    [[nodiscard]] QColor countdownChunkColor(NotificationType type)
    {
        NotificationBalloon balloon(type, "Title", "Message", false);
        balloon.resize(balloon.width(), BALLOON_HEIGHT);
        balloon.show();
        QApplication::processEvents();

        auto* bar = balloon.findChild<QProgressBar*>();
        REQUIRE(bar != nullptr);
        const auto image = bar->grab().toImage();
        return image.pixelColor(image.width() / 2, image.height() / 2);
    }
} // namespace

TEST_CASE("A NotificationBalloon sets no local style sheet",
          "[NotificationBalloon]")
{
    for (auto type : {NotificationType::Information, NotificationType::Success,
                      NotificationType::Warning, NotificationType::Error}) {
        NotificationBalloon balloon(type, "Title", "Message", false);
        balloon.addAction(NotificationAction{.title = "First", .handler = {}});

        REQUIRE(hasNoLocalStyleSheet(balloon));
    }
}

TEST_CASE("A NotificationBalloon's inline actions are link-style buttons",
          "[NotificationBalloon]")
{
    NotificationBalloon balloon(NotificationType::Information, "Title",
                                "Message", true);
    balloon.addAction(NotificationAction{.title = "First", .handler = {}});

    const auto buttons = balloon.findChildren<QToolButton*>();
    const auto it      = std::ranges::find_if(
        buttons,
        [](const QToolButton* button) { return button->text() == "First"; });
    REQUIRE(it != buttons.cend());
    REQUIRE((*it)->property("aideRole").toString() == "link");
}

TEST_CASE("A NotificationBalloon's countdown bar has a stable object name",
          "[NotificationBalloon]")
{
    const NotificationBalloon balloon(NotificationType::Information, "Title",
                                      "Message", false);

    REQUIRE(balloon.findChild<QProgressBar*>("aideNotificationCountdown") !=
            nullptr);
}

TEST_CASE(
    "A NotificationBalloon's countdown bar is painted in the "
    "severity's colour under the application style sheet",
    "[NotificationBalloon]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    manager.applyAppearance("Light", QApplication::font().family(),
                            QApplication::font().pointSize());

    const auto information = countdownChunkColor(NotificationType::Information);
    const auto error       = countdownChunkColor(NotificationType::Error);

    REQUIRE(information.alpha() > 0);
    REQUIRE(information != error);
    REQUIRE(information != QApplication::palette().color(QPalette::Highlight));
}

namespace
{
    // Colour of the balloon's severity stripe as Qt paints it.
    [[nodiscard]] QColor stripeColor(NotificationType type)
    {
        NotificationBalloon balloon(type, "Title", "Message", true);
        balloon.resize(balloon.width(), BALLOON_HEIGHT);
        balloon.show();
        QApplication::processEvents();

        auto* stripe = balloon.findChild<QWidget*>("aideSeverityStripe");
        REQUIRE(stripe != nullptr);
        const auto image = stripe->grab().toImage();
        return image.pixelColor(image.width() / 2, image.height() / 2);
    }
} // namespace

TEST_CASE(
    "A NotificationBalloon's stripe and countdown bar are painted in the "
    "active Theme's severity Design Token",
    "[NotificationBalloon]")
{
    AppearanceManager manager{std::make_shared<MockSettings>()};
    for (const auto* themeName : {"Light", "Dark"}) {
        manager.applyAppearance(themeName, QApplication::font().family(),
                                QApplication::font().pointSize());

        for (auto type :
             {NotificationType::Information, NotificationType::Success,
              NotificationType::Warning, NotificationType::Error}) {
            REQUIRE(stripeColor(type) == manager.severityColor(type));
            REQUIRE(countdownChunkColor(type) == manager.severityColor(type));
        }
    }
}
