#ifndef AIDE_PLUGIN_ROW_DELEGATE_HPP
#define AIDE_PLUGIN_ROW_DELEGATE_HPP

#include <functional>

#include <QColor>
#include <QStyledItemDelegate>

#include "settings/plugins/pluginstatus.hpp"

namespace aide::gui
{
    // Paints the rows of core::PluginListModel: a section as a bold title, a
    // Plugin as its name, version, vendor and tags above its status line,
    // coloured by its tone.
    class PluginRowDelegate : public QStyledItemDelegate
    {
        Q_OBJECT

    public:
        using ToneColor = std::function<QColor(core::PluginStatusTone)>;

        PluginRowDelegate(ToneColor toneColor, QObject* parent);

        void paint(QPainter* painter, const QStyleOptionViewItem& option,
                   const QModelIndex& index) const override;

        [[nodiscard]] QSize sizeHint(const QStyleOptionViewItem& option,
                                     const QModelIndex& index) const override;

    private:
        void paintPlugin(QPainter* painter, const QStyleOptionViewItem& option,
                         const QModelIndex& index) const;

        ToneColor m_toneColor;
    };
} // namespace aide::gui

#endif // AIDE_PLUGIN_ROW_DELEGATE_HPP
