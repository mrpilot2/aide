#include "toolwindowlabels.hpp"

#include <algorithm>

#include <QCoreApplication>

namespace aide::core::toolwindowlabels
{
    namespace
    {
        template <typename Table, typename Key, typename Projection>
            requires std::ranges::range<Table>
        QString nameIn(const Table& table, const Key& key,
                       Projection projection)
        {
            const auto it = std::ranges::find(table, key, projection);
            if (it == table.end()) { return {}; }
            return QCoreApplication::translate(CONTEXT, it->label);
        }
    } // namespace

    QString viewModeName(ToolWindowViewMode mode)
    {
        return nameIn(VIEW_MODES, mode, &ViewModeLabel::mode);
    }

    QString placeName(ToolWindowPlace place)
    {
        return nameIn(PLACES, place, &PlaceLabel::place);
    }

    QString stretchName(ToolWindowStretch direction)
    {
        return nameIn(STRETCHES, direction, &StretchLabel::direction);
    }
} // namespace aide::core::toolwindowlabels
