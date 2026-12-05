#ifndef AIDE_TOOL_WINDOW_LABELS_HPP
#define AIDE_TOOL_WINDOW_LABELS_HPP

#include <array>

#include <QString>
#include <QtGlobal>

#include <aide/toolwindowdescriptor.hpp>

#include "toolwindowview.hpp"

/**
 * @brief The one table of each Tool Window concept the menus list: View
 * Modes, places and Resize directions, in menu order, with their labels.
 *
 * The Window menu's Active Tool Window commands and every options menu use
 * these, so both list the same entries in the same order with the same text.
 * A label is translated by its Name function.
 */
namespace aide::core::toolwindowlabels
{
    /// The translation context of the labels.
    inline constexpr const char* CONTEXT{"aide::core::ToolWindowLabels"};

    struct ViewModeLabel
    {
        ToolWindowViewMode mode{ToolWindowViewMode::DockPinned};
        const char* label{nullptr};
    };

    struct PlaceLabel
    {
        ToolWindowPlace place{};
        const char* label{nullptr};
    };

    struct StretchLabel
    {
        ToolWindowStretch direction{ToolWindowStretch::Left};
        const char* label{nullptr};
    };

    /// The View Modes, in the order View Mode lists them.
    inline constexpr std::array VIEW_MODES{
        ViewModeLabel{.mode  = ToolWindowViewMode::DockPinned,
                      .label = QT_TRANSLATE_NOOP("aide::core::ToolWindowLabels",
                                                 "Dock Pinned")},
        ViewModeLabel{.mode  = ToolWindowViewMode::DockUnpinned,
                      .label = QT_TRANSLATE_NOOP("aide::core::ToolWindowLabels",
                                                 "Dock Unpinned")},
        ViewModeLabel{.mode  = ToolWindowViewMode::Float,
                      .label = QT_TRANSLATE_NOOP("aide::core::ToolWindowLabels",
                                                 "Float")},
        ViewModeLabel{.mode  = ToolWindowViewMode::Window,
                      .label = QT_TRANSLATE_NOOP("aide::core::ToolWindowLabels",
                                                 "Window")},
    };

    /// The six places, in the order Move To lists them.
    inline constexpr std::array PLACES{
        PlaceLabel{.place = {.anchor = ToolWindowAnchor::Left,
                             .split  = ToolWindowSplit::Primary},
                   .label = QT_TRANSLATE_NOOP("aide::core::ToolWindowLabels",
                                              "Left Top")},
        PlaceLabel{.place = {.anchor = ToolWindowAnchor::Left,
                             .split  = ToolWindowSplit::Secondary},
                   .label = QT_TRANSLATE_NOOP("aide::core::ToolWindowLabels",
                                              "Left Bottom")},
        PlaceLabel{.place = {.anchor = ToolWindowAnchor::Right,
                             .split  = ToolWindowSplit::Primary},
                   .label = QT_TRANSLATE_NOOP("aide::core::ToolWindowLabels",
                                              "Right Top")},
        PlaceLabel{.place = {.anchor = ToolWindowAnchor::Right,
                             .split  = ToolWindowSplit::Secondary},
                   .label = QT_TRANSLATE_NOOP("aide::core::ToolWindowLabels",
                                              "Right Bottom")},
        PlaceLabel{.place = {.anchor = ToolWindowAnchor::Bottom,
                             .split  = ToolWindowSplit::Primary},
                   .label = QT_TRANSLATE_NOOP("aide::core::ToolWindowLabels",
                                              "Bottom Left")},
        PlaceLabel{.place = {.anchor = ToolWindowAnchor::Bottom,
                             .split  = ToolWindowSplit::Secondary},
                   .label = QT_TRANSLATE_NOOP("aide::core::ToolWindowLabels",
                                              "Bottom Right")},
    };

    /// The Resize directions, in the order of ToolWindowStretch.
    inline constexpr std::array STRETCHES{
        StretchLabel{.direction = ToolWindowStretch::Left,
                     .label = QT_TRANSLATE_NOOP("aide::core::ToolWindowLabels",
                                                "Stretch to Left")},
        StretchLabel{.direction = ToolWindowStretch::Right,
                     .label = QT_TRANSLATE_NOOP("aide::core::ToolWindowLabels",
                                                "Stretch to Right")},
        StretchLabel{.direction = ToolWindowStretch::Top,
                     .label = QT_TRANSLATE_NOOP("aide::core::ToolWindowLabels",
                                                "Stretch to Top")},
        StretchLabel{.direction = ToolWindowStretch::Bottom,
                     .label = QT_TRANSLATE_NOOP("aide::core::ToolWindowLabels",
                                                "Stretch to Bottom")},
    };

    /// The translated label of @p mode.
    [[nodiscard]] QString viewModeName(ToolWindowViewMode mode);
    /// The translated label of @p place.
    [[nodiscard]] QString placeName(ToolWindowPlace place);
    /// The translated label of @p direction.
    [[nodiscard]] QString stretchName(ToolWindowStretch direction);
} // namespace aide::core::toolwindowlabels

#endif // AIDE_TOOL_WINDOW_LABELS_HPP
