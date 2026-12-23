#include <QFont>
#include <QFontMetrics>
#include <QPainter>
#include <QPalette>
#include <QPen>
#include <QStyle>

#include <aide/gui/widgets/aidegroupbox.hpp>

using aide::widgets::AideGroupBox;

namespace
{
    // Gap between the end of the title and the start of the separator line,
    // in multiples of the title font's average character width.
    constexpr int TITLE_LINE_GAP_CHARS{1};

    QFont titleFontFor(const QFont& base)
    {
        QFont font(base);
        font.setBold(true);
        return font;
    }
} // namespace

AideGroupBox::AideGroupBox(QWidget* parent)
    : QGroupBox(parent)
{}

AideGroupBox::AideGroupBox(const QString& title, QWidget* parent)
    : QGroupBox(title, parent)
{}

bool AideGroupBox::usesStylePainting() const
{
    return isCheckable() || !styleSheet().isEmpty();
}

void AideGroupBox::paintEvent(QPaintEvent* event)
{
    if (usesStylePainting()) {
        QGroupBox::paintEvent(event);
        return;
    }

    QPainter painter(this);
    const QFont titleFont = titleFontFor(font());
    painter.setFont(titleFont);
    const QFontMetrics metrics(titleFont);

    const QRect titleRow(0, 0, width(), metrics.height());
    constexpr int textFlags = Qt::AlignLeft | Qt::AlignVCenter |
                              Qt::TextShowMnemonic | Qt::TextSingleLine;

    int lineStart = 0;
    if (!title().isEmpty()) {
        const QString shownTitle =
            metrics.elidedText(title(), Qt::ElideRight, width(), textFlags);
        const int textWidth =
            metrics.boundingRect(titleRow, textFlags, shownTitle).width();
        const QRect textRect(titleRow.topLeft(),
                             QSize(textWidth, titleRow.height()));

        style()->drawItemText(
            &painter, QStyle::visualRect(layoutDirection(), rect(), textRect),
            textFlags, palette(), isEnabled(), shownTitle,
            QPalette::WindowText);

        lineStart =
            textWidth + (TITLE_LINE_GAP_CHARS * metrics.averageCharWidth());
    }

    if (lineStart >= width()) { return; }

    const int lineY = titleRow.center().y();
    const QRect lineRect =
        QStyle::visualRect(layoutDirection(), rect(),
                           QRect(lineStart, lineY, width() - lineStart, 1));

    painter.setPen(QPen(palette().color(QPalette::Mid), 0));
    painter.drawLine(lineRect.left(), lineY, lineRect.right(), lineY);
}
