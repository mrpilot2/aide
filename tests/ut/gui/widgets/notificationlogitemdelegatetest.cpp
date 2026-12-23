#include <optional>

#include <catch2/catch_test_macros.hpp>

#include <QMouseEvent>
#include <QStandardItemModel>
#include <QStyleOptionViewItem>

#include <aide/notification.hpp>
#include <aide/notificationaction.hpp>

#include "mocksettings.hpp"
#include "notifications/notificationlogmodel.hpp"
#include "widgets/notificationlogitemdelegate.hpp"

using aide::Notification;
using aide::NotificationAction;
using aide::core::NotificationLogModel;
using aide::test::MockSettings;
using aide::widgets::NotificationLogItemDelegate;

namespace
{
    constexpr int kCardWidth{400};

    // A model holding one notification card with actionCount actions; the
    // i-th action's handler stores i in clickedAction.
    class OneCardModel
    {
    public:
        OneCardModel(int actionCount, std::optional<int>& clickedAction)
        {
            Notification notification;
            notification.title   = "Build finished";
            notification.content = "The build finished without errors.";
            for (int i = 0; i < actionCount; ++i) {
                notification.actions.push_back(
                    NotificationAction{.title   = QString("Action %1").arg(i),
                                       .handler = [&clickedAction, i] {
                                           clickedAction = i;
                                       }});
            }

            auto* item = new QStandardItem;
            item->setData(QVariant::fromValue(notification),
                          NotificationLogModel::NotificationRole);
            m_model.appendRow(item);
        }

        [[nodiscard]] QModelIndex index() const { return m_model.index(0, 0); }

    private:
        QStandardItemModel m_model;
    };

    QStyleOptionViewItem optionOfHeight(int height)
    {
        QStyleOptionViewItem option;
        option.rect = QRect(0, 0, kCardWidth, height);
        return option;
    }

    int cardHeight(const NotificationLogItemDelegate& delegate, int actionCount)
    {
        std::optional<int> unused;
        const OneCardModel card{actionCount, unused};
        return delegate.sizeHint(optionOfHeight(0), card.index()).height();
    }

    bool releaseMouseAt(NotificationLogItemDelegate& delegate,
                        const QStyleOptionViewItem& option,
                        const QModelIndex& index, QPoint pos)
    {
        QMouseEvent release(QEvent::MouseButtonRelease, pos, pos,
                            Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
        return delegate.editorEvent(&release, nullptr, option, index);
    }
} // namespace

TEST_CASE("NotificationLogItemDelegate adds one row for a card's actions",
          "[NotificationLogItemDelegate]")
{
    MockSettings settings;
    const NotificationLogItemDelegate delegate{settings};

    const int withoutActions = cardHeight(delegate, 0);
    const int withOneAction  = cardHeight(delegate, 1);

    CHECK(withOneAction > withoutActions);
    // Two inline actions and the "More" link for the rest share that row.
    CHECK(cardHeight(delegate, 2) == withOneAction);
    CHECK(cardHeight(delegate, 3) == withOneAction);
}

TEST_CASE("NotificationLogItemDelegate runs an inline action clicked on",
          "[NotificationLogItemDelegate]")
{
    MockSettings settings;
    NotificationLogItemDelegate delegate{settings};
    std::optional<int> clickedAction;
    const OneCardModel card{2, clickedAction};

    const int withoutActions = cardHeight(delegate, 0);
    const auto option        = optionOfHeight(cardHeight(delegate, 2));

    // The action row lies in the strip the actions add to the card. The scan
    // runs left to right, so the first link it hits is the first action.
    bool handled = false;
    for (int row = withoutActions; row < option.rect.height() && !handled;
         ++row) {
        for (int column = 0; column < kCardWidth && !handled; ++column) {
            handled =
                releaseMouseAt(delegate, option, card.index(), {column, row});
        }
    }

    REQUIRE(handled);
    CHECK(clickedAction == 0);
}

TEST_CASE("NotificationLogItemDelegate ignores clicks beside its links",
          "[NotificationLogItemDelegate]")
{
    MockSettings settings;
    NotificationLogItemDelegate delegate{settings};
    std::optional<int> clickedAction;
    const OneCardModel card{2, clickedAction};
    const auto option = optionOfHeight(cardHeight(delegate, 2));
    const QPoint bottomRight{kCardWidth - 1, option.rect.height() - 1};

    SECTION("a release below the action row")
    {
        CHECK_FALSE(
            releaseMouseAt(delegate, option, card.index(), bottomRight));
    }

    SECTION("a press instead of a release")
    {
        QMouseEvent press(QEvent::MouseButtonPress, bottomRight, bottomRight,
                          Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        CHECK_FALSE(
            delegate.editorEvent(&press, nullptr, option, card.index()));
    }

    CHECK_FALSE(clickedAction.has_value());
}
