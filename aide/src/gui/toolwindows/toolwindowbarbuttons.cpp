#include "toolwindowbarbuttons.hpp"

#include <algorithm>
#include <utility>

#include <QAction>
#include <QMenu>
#include <QToolButton>

using aide::gui::ToolWindowBarButtons;

namespace
{
    constexpr char16_t midlineEllipsis{u'⋯'};
    // Larger than the style's default, as the bar is the only place that
    // shows the icon permanently.
    constexpr int barIconSize{22};

    QString barButtonName(const aide::HierarchicalId& id)
    {
        return QStringLiteral("aide_toolWindowBarButton/%1")
            .arg(QString::fromStdString(id.name()));
    }
} // namespace

ToolWindowBarButtons::ToolWindowBarButtons(
    ToolWindowBars bars, std::function<std::vector<QAction*>()> removedActions)
    : m_bars{bars}
    , m_removedActions{std::move(removedActions)}
{
    createMoreButton();
}

void ToolWindowBarButtons::createMoreButton()
{
    auto* button = new QToolButton;
    button->setObjectName("aide_moreToolWindows");
    button->setAutoRaise(true);
    button->setFocusPolicy(Qt::NoFocus);
    button->setText(QString{midlineEllipsis});
    button->setToolTip(tr("More Tool Windows"));
    button->setPopupMode(QToolButton::InstantPopup);
    // No menu indicator: the button only ever opens its menu.
    button->setStyleSheet(
        QStringLiteral("QToolButton::menu-indicator { image: none; }"));

    m_moreMenu = new QMenu(button);
    connect(m_moreMenu, &QMenu::aboutToShow, this,
            &ToolWindowBarButtons::fillMoreMenu);
    button->setMenu(m_moreMenu);
    if (m_bars.left != nullptr) {
        m_bars.left->setMoreButton(button);
    } else {
        // No bar takes it over.
        button->deleteLater();
    }
}

void ToolWindowBarButtons::fillMoreMenu()
{
    // Keeps the activate actions: clear() deletes only what the menu owns.
    m_moreMenu->clear();
    auto removed = m_removedActions();
    std::ranges::sort(removed, [](const QAction* lhs, const QAction* rhs) {
        return lhs->text().localeAwareCompare(rhs->text()) < 0;
    });
    for (auto* action : removed) {
        m_moreMenu->addAction(action);
    }
    if (removed.empty()) {
        m_moreMenu->addAction(tr("No hidden tool windows"))->setEnabled(false);
    }
}

QToolButton* ToolWindowBarButtons::create(
    const ToolWindowDescriptor& descriptor, bool showName)
{
    auto* button = new QToolButton;
    button->setObjectName(barButtonName(descriptor.id()));
    button->setAutoRaise(true);
    button->setCheckable(true);
    // Clicking a bar button leaves the focus where it is, so a click on the
    // button of a focused Tool Window hides it.
    button->setFocusPolicy(Qt::NoFocus);
    button->setIcon(descriptor.icon());
    button->setIconSize({barIconSize, barIconSize});
    style(*button, descriptor.title(), showName);
    return button;
}

void ToolWindowBarButtons::style(QToolButton& button, const QString& title,
                                 bool showName)
{
    // Without an icon the first letter stands in for it.
    if (button.icon().isNull()) {
        button.setText(showName ? title : title.left(1));
        button.setToolButtonStyle(Qt::ToolButtonTextOnly);
        return;
    }
    button.setText(showName ? title : QString{});
    button.setToolButtonStyle(showName ? Qt::ToolButtonTextUnderIcon
                                       : Qt::ToolButtonIconOnly);
}

void ToolWindowBarButtons::move(ToolWindowEntry::Bar& bar,
                                core::ToolWindowPlace place) const
{
    if (bar.button == nullptr) { return; }
    if (auto* from = m_bars.at(bar.place.anchor); from != nullptr) {
        from->removeButton(bar.button);
    }
    bar.place    = place;
    auto* target = m_bars.at(place.anchor);
    if (bar.onBar && target != nullptr) {
        target->addButton(bar.button, place.split);
    } else {
        bar.button->hide();
    }
}

void ToolWindowBarButtons::remove(ToolWindowEntry::Bar& bar) const
{
    auto* button = bar.button.data();
    if (button == nullptr) { return; }
    if (auto* from = m_bars.at(bar.place.anchor); from != nullptr) {
        from->removeButton(button);
    }
    button->hide();
    // Later, as a click on this very button may have led here.
    button->deleteLater();
}

void ToolWindowBarButtons::setBarsShown(bool shown) const
{
    for (auto* bar : {m_bars.left, m_bars.right, m_bars.bottom}) {
        if (bar != nullptr) { bar->setShown(shown); }
    }
}

void ToolWindowBarButtons::setChecked(const ToolWindowEntry::Bar& bar,
                                      bool checked)
{
    if (bar.button != nullptr) { bar.button->setChecked(checked); }
}

void ToolWindowBarButtons::updateToolTip(const ToolWindowEntry::Bar& bar,
                                         const QAction* activateAction)
{
    if (bar.button == nullptr || activateAction == nullptr) { return; }
    const auto& title   = activateAction->text();
    const auto shortcut = activateAction->shortcut();
    bar.button->setToolTip(
        shortcut.isEmpty()
            ? title
            : QStringLiteral("%1 (%2)").arg(
                  title, shortcut.toString(QKeySequence::NativeText)));
}
