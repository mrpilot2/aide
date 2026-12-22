#ifndef AIDE_TOOL_WINDOW_DRAG_CONTROLLER_HPP
#define AIDE_TOOL_WINDOW_DRAG_CONTROLLER_HPP

#include <functional>
#include <optional>

#include <QObject>
#include <QPoint>
#include <QPointer>
#include <QRect>

#include "toolwindows/toolwindowview.hpp"

class QMouseEvent;
class QWidget;

namespace aide::gui
{
    class ToolWindowDropOverlay;

    /**
     * @brief The place a drop at @p pos in an area of @p size goes to, if
     * any. A side laid out side by side in @p appearance halves its band
     * across instead of along the edge, Primary at the edge.
     */
    [[nodiscard]] std::optional<core::ToolWindowPlace> dropPlaceAt(
        QSize size, QPoint pos,
        const core::ToolWindowAppearance& appearance = {});

    /// The part of an area of @p size highlighted while aiming at @p place.
    [[nodiscard]] QRect dropRect(
        QSize size, core::ToolWindowPlace place,
        const core::ToolWindowAppearance& appearance = {});

    /**
     * @brief Drags Tool Windows by their title bars onto the six places
     * (ADR 0002).
     *
     * ADS's own dragging stays off: it would offer free-form docking and the
     * central area. Instead this filter takes the left mouse button on every
     * registered drag handle. While a drag runs, an overlay over the target
     * widget highlights the place under the cursor: a band along the left,
     * right or bottom edge, halved into the two Splits. Releasing over a
     * place reports it, after the event has been handled, because the move
     * may destroy the handle; releasing anywhere else does nothing.
     */
    class ToolWindowDragController : public QObject
    {
        Q_OBJECT
    public:
        /// Which Tool Window a drag handle belongs to right now.
        using Resolver =
            std::function<std::optional<HierarchicalId>(const QObject*)>;
        /// Called with the dragged Tool Window and the place it was dropped.
        using DropHandler =
            std::function<void(const HierarchicalId&, core::ToolWindowPlace)>;

        ToolWindowDragController(QWidget& target, Resolver resolver,
                                 DropHandler onDrop);
        ~ToolWindowDragController() override;
        ToolWindowDragController(const ToolWindowDragController&) = delete;
        ToolWindowDragController& operator=(const ToolWindowDragController&) =
            delete;
        ToolWindowDragController(ToolWindowDragController&&) = delete;
        ToolWindowDragController& operator=(ToolWindowDragController&&) =
            delete;

        /// Lets the user drag a Tool Window by @p handle.
        void addHandle(QWidget* handle);

        /// The layout the drop places follow.
        void setAppearance(const core::ToolWindowAppearance& appearance);

    protected:
        bool eventFilter(QObject* watched, QEvent* event) override;

    private:
        bool press(QObject* watched, const QMouseEvent& event);
        bool move(const QMouseEvent& event);
        bool release(const QMouseEvent& event);
        void finish();
        [[nodiscard]] std::optional<core::ToolWindowPlace> placeUnder(
            const QMouseEvent& event) const;

        // cppcheck-suppress uninitMemberVarPrivate
        QWidget& m_target;
        Resolver m_resolver;
        DropHandler m_onDrop;
        QPointer<ToolWindowDropOverlay> m_overlay;

        std::optional<HierarchicalId> m_dragged;
        QPoint m_pressPosition;
        bool m_dragging{false};
        core::ToolWindowAppearance m_appearance;
    };
} // namespace aide::gui

#endif // AIDE_TOOL_WINDOW_DRAG_CONTROLLER_HPP
