#ifndef AIDE_TOOL_WINDOW_LABELS_HPP
#define AIDE_TOOL_WINDOW_LABELS_HPP

#include <array>

#include <QString>
#include <QtGlobal>

#include <aide/toolwindowdescriptor.hpp>

#include "toolwindowview.hpp"

namespace aide::core
{
    /**
     * @brief The one table of each Tool Window concept the menus list: View
     * Modes, places and Resize directions, in menu order, with their
     * labels.
     *
     * The Window menu's Active Tool Window commands and every options menu
     * use these, so both list the same entries in the same order with the
     * same text. A label is translated by its Name function.
     */
    namespace toolwindowlabels
    {
        /// The translation context of the labels.
        inline constexpr const char* CONTEXT{"aide::core::ToolWindowLabels"};

        struct ViewModeLabel
        {
            ToolWindowViewMode mode;
            const char* label;
        };

        struct PlaceLabel
        {
            ToolWindowPlace place;
            const char* label;
        };

        struct StretchLabel
        {
            ToolWindowStretch direction;
            const char* label;
        };

        /// The View Modes, in the order View Mode lists them.
        inline constexpr std::array VIEW_MODES{
            ViewModeLabel{ToolWindowViewMode::DockPinned,
                          QT_TRANSLATE_NOOP("aide::core::ToolWindowLabels",
                                            "Dock Pinned")},
            ViewModeLabel{ToolWindowViewMode::DockUnpinned,
                          QT_TRANSLATE_NOOP("aide::core::ToolWindowLabels",
                                            "Dock Unpinned")},
            ViewModeLabel{
                ToolWindowViewMode::Float,
                QT_TRANSLATE_NOOP("aide::core::ToolWindowLabels", "Float")},
            ViewModeLabel{
                ToolWindowViewMode::Window,
                QT_TRANSLATE_NOOP("aide::core::ToolWindowLabels", "Window")},
        };

        /// The six places, in the order Move To lists them.
        inline constexpr std::array PLACES{
            PlaceLabel{
                {ToolWindowAnchor::Left, ToolWindowSplit::Primary},
                QT_TRANSLATE_NOOP("aide::core::ToolWindowLabels", "Left Top")},
            PlaceLabel{{ToolWindowAnchor::Left, ToolWindowSplit::Secondary},
                       QT_TRANSLATE_NOOP("aide::core::ToolWindowLabels",
                                         "Left Bottom")},
            PlaceLabel{
                {ToolWindowAnchor::Right, ToolWindowSplit::Primary},
                QT_TRANSLATE_NOOP("aide::core::ToolWindowLabels", "Right Top")},
            PlaceLabel{{ToolWindowAnchor::Right, ToolWindowSplit::Secondary},
                       QT_TRANSLATE_NOOP("aide::core::ToolWindowLabels",
                                         "Right Bottom")},
            PlaceLabel{{ToolWindowAnchor::Bottom, ToolWindowSplit::Primary},
                       QT_TRANSLATE_NOOP("aide::core::ToolWindowLabels",
                                         "Bottom Left")},
            PlaceLabel{{ToolWindowAnchor::Bottom, ToolWindowSplit::Secondary},
                       QT_TRANSLATE_NOOP("aide::core::ToolWindowLabels",
                                         "Bottom Right")},
        };

        /// The Resize directions, in the order of ToolWindowStretch.
        inline constexpr std::array STRETCHES{
            StretchLabel{ToolWindowStretch::Left,
                         QT_TRANSLATE_NOOP("aide::core::ToolWindowLabels",
                                           "Stretch to Left")},
            StretchLabel{ToolWindowStretch::Right,
                         QT_TRANSLATE_NOOP("aide::core::ToolWindowLabels",
                                           "Stretch to Right")},
            StretchLabel{ToolWindowStretch::Top,
                         QT_TRANSLATE_NOOP("aide::core::ToolWindowLabels",
                                           "Stretch to Top")},
            StretchLabel{ToolWindowStretch::Bottom,
                         QT_TRANSLATE_NOOP("aide::core::ToolWindowLabels",
                                           "Stretch to Bottom")},
        };

        /// The translated label of @p mode.
        [[nodiscard]] QString viewModeName(ToolWindowViewMode mode);
        /// The translated label of @p place.
        [[nodiscard]] QString placeName(ToolWindowPlace place);
        /// The translated label of @p direction.
        [[nodiscard]] QString stretchName(ToolWindowStretch direction);
    } // namespace toolwindowlabels
} // namespace aide::core

#endif // AIDE_TOOL_WINDOW_LABELS_HPP
