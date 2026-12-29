#include "pluginrowdelegate.hpp"

#include <utility>

#include <QApplication>
#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>

#include "appearance/designtokens.hpp"
#include "settings/plugins/pluginlistmodel.hpp"

using aide::core::PluginListModel;
using aide::core::PluginStatusTone;
using aide::gui::PluginRowDelegate;

namespace
{
    constexpr int padding{4};
    constexpr int sectionTopPadding{8};
    constexpr int tagSpacing{6};
    constexpr int tagPadding{4};
    // The design system's radius-control.
    constexpr qreal tagRadius{4.0};

    bool isSection(const QModelIndex& index)
    {
        return !index.parent().isValid();
    }

    QFont boldFont(QFont font)
    {
        font.setBold(true);
        return font;
    }
} // namespace

PluginRowDelegate::PluginRowDelegate(ToneColor toneColor, QObject* parent)
    : QStyledItemDelegate(parent)
    , m_toneColor(std::move(toneColor))
{}

void PluginRowDelegate::paint(QPainter* painter,
                              const QStyleOptionViewItem& option,
                              const QModelIndex& index) const
{
    if (isSection(index)) {
        painter->save();
        painter->setFont(boldFont(option.font));
        painter->setPen(option.palette.color(QPalette::Text));
        const auto rect =
            option.rect.adjusted(padding, sectionTopPadding, -padding, 0);
        painter->drawText(rect, Qt::AlignLeft | Qt::AlignVCenter,
                          index.data().toString());
        painter->restore();
        return;
    }
    paintPlugin(painter, option, index);
}

void PluginRowDelegate::paintPlugin(QPainter* painter,
                                    const QStyleOptionViewItem& option,
                                    const QModelIndex& index) const
{
    QStyleOptionViewItem background{option};
    initStyleOption(&background, index);
    background.text.clear();
    const auto* style = option.widget != nullptr ? option.widget->style()
                                                 : QApplication::style();
    style->drawControl(QStyle::CE_ItemViewItem, &background, painter,
                       option.widget);

    const bool selected  = (option.state & QStyle::State_Selected) != 0;
    const auto textColor = option.palette.color(
        selected ? QPalette::HighlightedText : QPalette::Text);
    const auto quietColor = option.palette.color(
        selected ? QPalette::HighlightedText : QPalette::PlaceholderText);

    painter->save();
    const QFontMetrics metrics{option.font};
    const auto area =
        option.rect.adjusted(padding, padding, -padding, -padding);
    const int lineHeight = metrics.height();

    // First line: name, "version · vendor", tags.
    const auto bold = boldFont(option.font);
    painter->setFont(bold);
    painter->setPen(textColor);
    const auto name = index.data().toString();
    painter->drawText(area.left(), area.top() + metrics.ascent(), name);
    int left =
        area.left() + QFontMetrics{bold}.horizontalAdvance(name) + tagSpacing;

    QStringList facts;
    for (const auto role :
         {PluginListModel::VersionRole, PluginListModel::VendorRole}) {
        if (const auto text = index.data(role).toString(); !text.isEmpty()) {
            facts << text;
        }
    }
    if (!facts.isEmpty()) {
        // Versions are data: in the Data font.
        const auto dataFont = aide::design::dataFont(option.font);
        const auto text     = facts.join(QStringLiteral(" · "));
        painter->setFont(dataFont);
        painter->setPen(quietColor);
        painter->drawText(left, area.top() + metrics.ascent(), text);
        left += QFontMetrics{dataFont}.horizontalAdvance(text) + tagSpacing;
    }
    painter->setFont(option.font);

    for (const auto& tag :
         index.data(PluginListModel::TagsRole).toStringList()) {
        const QRect tagRect{left, area.top(),
                            metrics.horizontalAdvance(tag) + (2 * tagPadding),
                            lineHeight};
        QPainterPath path;
        path.addRoundedRect(tagRect, tagRadius, tagRadius);
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(quietColor);
        painter->drawPath(path);
        painter->drawText(tagRect, Qt::AlignCenter, tag);
        left = tagRect.right() + tagSpacing;
    }

    // Second line: the status in the colour of its tone.
    const auto tone =
        index.data(PluginListModel::ToneRole).value<PluginStatusTone>();
    const auto toneColor = m_toneColor ? m_toneColor(tone) : QColor{};
    painter->setPen(selected || !toneColor.isValid() ? quietColor : toneColor);
    const auto status =
        metrics.elidedText(index.data(PluginListModel::StatusRole).toString(),
                           Qt::ElideRight, area.width());
    painter->drawText(area.left(), area.top() + lineHeight + metrics.ascent(),
                      status);
    painter->restore();
}

QSize PluginRowDelegate::sizeHint(const QStyleOptionViewItem& option,
                                  const QModelIndex& index) const
{
    const QFontMetrics metrics{option.font};
    if (isSection(index)) {
        return {0, metrics.height() + sectionTopPadding + padding};
    }
    return {0, (2 * metrics.height()) + (2 * padding)};
}
