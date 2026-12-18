#include "toolwindowbarbutton.hpp"

#include <QPalette>
#include <QStyleOptionToolButton>
#include <QStylePainter>

using aide::gui::ToolWindowBarButton;

namespace
{
    constexpr int minimumSide{32};
    constexpr qreal cornerRadius{6.0};

    // Translucent, so the fills suit light and dark palettes and the icon
    // keeps its contrast.
    constexpr float activeOpacity{0.45F};
    constexpr float visibleOpacity{0.14F};
    constexpr float hoverOpacity{0.08F};
    constexpr float pressedOpacity{0.18F};

    QColor translucent(QColor color, float opacity)
    {
        color.setAlphaF(opacity);
        return color;
    }
} // namespace

ToolWindowBarButton::ToolWindowBarButton(QWidget* parent)
    : QToolButton(parent)
{
    // Also makes QToolButton repaint when the mouse enters or leaves.
    setAutoRaise(true);
    // Clicking a bar button leaves the focus where it is, so a click on the
    // button of a focused Tool Window hides it.
    setFocusPolicy(Qt::NoFocus);
}

bool ToolWindowBarButton::isActiveToolWindow() const
{
    return m_activeToolWindow;
}

void ToolWindowBarButton::setActiveToolWindow(bool active)
{
    if (m_activeToolWindow == active) { return; }
    m_activeToolWindow = active;
    update();
}

QSize ToolWindowBarButton::sizeHint() const
{
    return QToolButton::sizeHint().expandedTo({minimumSide, minimumSide});
}

void ToolWindowBarButton::paintEvent(QPaintEvent* /*event*/)
{
    QStylePainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    // Always the active window's colours: the main window is inactive while
    // the user works in a floating Tool Window, and the highlight must not
    // turn grey then.
    const auto fill = [&](QPalette::ColorRole role, float opacity) {
        painter.setBrush(
            translucent(palette().color(QPalette::Active, role), opacity));
        painter.drawRoundedRect(rect(), cornerRadius, cornerRadius);
    };

    if (m_activeToolWindow) {
        fill(QPalette::Highlight, activeOpacity);
    } else if (isChecked()) {
        fill(QPalette::WindowText, visibleOpacity);
    }
    if (isDown()) {
        fill(QPalette::WindowText, pressedOpacity);
    } else if (isEnabled() && underMouse()) {
        fill(QPalette::WindowText, hoverOpacity);
    }

    // Only the style's label: no frame and no menu indicator.
    QStyleOptionToolButton option;
    initStyleOption(&option);
    painter.drawControl(QStyle::CE_ToolButtonLabel, option);
}
