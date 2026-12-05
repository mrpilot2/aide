#include "toolwindowbar.hpp"

#include <QAbstractButton>
#include <QBoxLayout>
#include <QFrame>

using aide::ToolWindowAnchor;
using aide::ToolWindowSplit;
using aide::gui::ToolWindowBar;

namespace
{
    QString barName(ToolWindowAnchor anchor)
    {
        switch (anchor) {
        case ToolWindowAnchor::Left:
            return QStringLiteral("aide_toolWindowBar/Left");
        case ToolWindowAnchor::Right:
            return QStringLiteral("aide_toolWindowBar/Right");
        case ToolWindowAnchor::Bottom:
            return QStringLiteral("aide_toolWindowBar/Bottom");
        }
        return {};
    }

    QBoxLayout::Direction direction(ToolWindowAnchor anchor)
    {
        return anchor == ToolWindowAnchor::Bottom ? QBoxLayout::LeftToRight
                                                  : QBoxLayout::TopToBottom;
    }

    QBoxLayout* createGroup(ToolWindowAnchor anchor)
    {
        auto* group = new QBoxLayout(direction(anchor));
        group->setContentsMargins(0, 0, 0, 0);
        group->setSpacing(0);
        return group;
    }
} // namespace

ToolWindowBar::ToolWindowBar(ToolWindowAnchor anchor, QWidget* parent)
    : QWidget(parent)
    , m_primary{createGroup(anchor)}
    , m_separator{new QFrame(this)}
    , m_secondary{createGroup(anchor)}
    , m_more{createGroup(anchor)}
{
    setObjectName(barName(anchor));
    // Right-clicking a bar or its buttons opens nothing, not even a parent's
    // menu.
    setContextMenuPolicy(Qt::PreventContextMenu);

    m_separator->setObjectName("aide_toolWindowBarSeparator");
    m_separator->setFrameShape(
        anchor == ToolWindowAnchor::Bottom ? QFrame::VLine : QFrame::HLine);
    m_separator->setFrameShadow(QFrame::Sunken);

    auto* layout = new QBoxLayout(direction(anchor), this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addLayout(m_primary);
    layout->addWidget(m_separator);
    layout->addLayout(m_secondary);
    layout->addLayout(m_more);
    layout->addStretch();

    updateVisibility();
}

void ToolWindowBar::addButton(QAbstractButton* button, ToolWindowSplit split)
{
    removeButton(button);
    button->setParent(this);
    button->setContextMenuPolicy(Qt::PreventContextMenu);
    group(split)->addWidget(button);
    button->show();
    updateVisibility();
}

void ToolWindowBar::removeButton(QAbstractButton* button)
{
    m_primary->removeWidget(button);
    m_secondary->removeWidget(button);
    updateVisibility();
}

void ToolWindowBar::setMoreButton(QAbstractButton* button)
{
    button->setParent(this);
    button->setContextMenuPolicy(Qt::PreventContextMenu);
    m_more->addWidget(button);
    button->show();
    updateVisibility();
}

void ToolWindowBar::updateVisibility()
{
    const bool hasPrimary   = m_primary->count() > 0;
    const bool hasSecondary = m_secondary->count() > 0;
    const bool hasMore      = m_more->count() > 0;
    m_separator->setVisible(hasPrimary && hasSecondary);
    setVisible(m_shown && (hasPrimary || hasSecondary || hasMore));
}

void ToolWindowBar::setShown(bool shown)
{
    m_shown = shown;
    updateVisibility();
}

QBoxLayout* ToolWindowBar::group(ToolWindowSplit split) const
{
    return split == ToolWindowSplit::Primary ? m_primary : m_secondary;
}

ToolWindowBar* aide::gui::ToolWindowBars::at(ToolWindowAnchor anchor) const
{
    switch (anchor) {
    case ToolWindowAnchor::Left:
        return left;
    case ToolWindowAnchor::Right:
        return right;
    case ToolWindowAnchor::Bottom:
        return bottom;
    }
    return nullptr;
}
