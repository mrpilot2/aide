#include "toolwindowdragcontroller.hpp"

#include <array>
#include <utility>

#include <QApplication>
#include <QMouseEvent>
#include <QPainter>
#include <QTimer>
#include <QWidget>

using aide::HierarchicalId;
using aide::ToolWindowAnchor;
using aide::ToolWindowSplit;
using aide::core::ToolWindowPlace;
using aide::gui::ToolWindowDragController;

namespace
{
    // A drop band along an edge is this fraction of the area's extent
    // across that edge.
    constexpr int BAND_DIVISOR{4};
    constexpr int HIGHLIGHT_FILL_ALPHA{64};
    constexpr int HIGHLIGHT_BORDER_WIDTH{2};

    int bandWidth(QSize size)
    {
        return size.width() / BAND_DIVISOR;
    }

    int bandHeight(QSize size)
    {
        return size.height() / BAND_DIVISOR;
    }

    bool isSideBySide(ToolWindowAnchor anchor,
                      const aide::core::ToolWindowAppearance& appearance)
    {
        return (anchor == ToolWindowAnchor::Left &&
                appearance.sideBySideLeft) ||
               (anchor == ToolWindowAnchor::Right &&
                appearance.sideBySideRight);
    }

} // namespace

namespace aide::gui
{
    // Paints the place a drop would go to over the whole target widget,
    // without taking mouse events away from the drag.
    class ToolWindowDropOverlay : public QWidget
    {
    public:
        explicit ToolWindowDropOverlay(QWidget& target)
            : QWidget(&target)
        {
            setObjectName("aide_toolWindowDropOverlay");
            setAttribute(Qt::WA_TransparentForMouseEvents);
            setAttribute(Qt::WA_NoSystemBackground);
            hide();
        }

        void setPlace(std::optional<ToolWindowPlace> place,
                      const core::ToolWindowAppearance& appearance)
        {
            if (place == m_place && appearance == m_appearance) { return; }
            m_place      = place;
            m_appearance = appearance;
            update();
        }

    protected:
        void paintEvent(QPaintEvent* /*event*/) override
        {
            if (!m_place.has_value()) { return; }
            QPainter painter(this);
            auto fill         = palette().color(QPalette::Highlight);
            const auto border = fill;
            fill.setAlpha(HIGHLIGHT_FILL_ALPHA);
            painter.setPen(QPen(border, HIGHLIGHT_BORDER_WIDTH));
            painter.setBrush(fill);
            painter.drawRect(dropRect(size(), *m_place, m_appearance)
                                 .adjusted(HIGHLIGHT_BORDER_WIDTH,
                                           HIGHLIGHT_BORDER_WIDTH,
                                           -HIGHLIGHT_BORDER_WIDTH,
                                           -HIGHLIGHT_BORDER_WIDTH));
        }

    private:
        std::optional<ToolWindowPlace> m_place;
        core::ToolWindowAppearance m_appearance;
    };
} // namespace aide::gui

std::optional<ToolWindowPlace> aide::gui::dropPlaceAt(
    QSize size, QPoint pos, const core::ToolWindowAppearance& appearance)
{
    const int width  = bandWidth(size);
    const int height = bandHeight(size);
    if (width <= 0 || height <= 0) { return {}; }

    // How deep into each edge's band the point is, relative to the band, so
    // the nearest edge wins in the corners. The top edge takes no drop.
    struct Candidate
    {
        ToolWindowAnchor anchor;
        double depth;
    };
    const std::array candidates{
        Candidate{.anchor = ToolWindowAnchor::Left,
                  .depth  = static_cast<double>(pos.x()) / width},
        Candidate{.anchor = ToolWindowAnchor::Right,
                  .depth = static_cast<double>(size.width() - pos.x()) / width},
        Candidate{
            .anchor = ToolWindowAnchor::Bottom,
            .depth  = static_cast<double>(size.height() - pos.y()) / height},
    };
    const Candidate* nearest{nullptr};
    for (const auto& candidate : candidates) {
        if (candidate.depth < 1.0 &&
            (nearest == nullptr || candidate.depth < nearest->depth)) {
            nearest = &candidate;
        }
    }
    if (nearest == nullptr) { return {}; }

    bool firstHalf = nearest->anchor == ToolWindowAnchor::Bottom
                         ? pos.x() < size.width() / 2
                         : pos.y() < size.height() / 2;
    if (isSideBySide(nearest->anchor, appearance)) {
        // The outer half of the band, at the edge, is Primary.
        firstHalf = nearest->depth < 1.0 / 2;
    }
    return ToolWindowPlace{.anchor = nearest->anchor,
                           .split  = firstHalf ? ToolWindowSplit::Primary
                                               : ToolWindowSplit::Secondary};
}

QRect aide::gui::dropRect(QSize size, ToolWindowPlace place,
                          const core::ToolWindowAppearance& appearance)
{
    const bool primary   = place.split == ToolWindowSplit::Primary;
    const int halfWidth  = size.width() / 2;
    const int halfHeight = size.height() / 2;

    if (isSideBySide(place.anchor, appearance)) {
        const int band      = bandWidth(size);
        const int outer     = band / 2;
        const bool atLeft   = place.anchor == ToolWindowAnchor::Left;
        const int bandStart = atLeft ? 0 : size.width() - band;
        // Primary is the half at the edge.
        const bool firstPart = primary == atLeft;
        return {firstPart ? bandStart : bandStart + outer, 0,
                firstPart ? outer : band - outer, size.height()};
    }

    switch (place.anchor) {
    case ToolWindowAnchor::Left:
        return {0, primary ? 0 : halfHeight, bandWidth(size),
                primary ? halfHeight : size.height() - halfHeight};
    case ToolWindowAnchor::Right:
        return {size.width() - bandWidth(size), primary ? 0 : halfHeight,
                bandWidth(size),
                primary ? halfHeight : size.height() - halfHeight};
    case ToolWindowAnchor::Bottom:
        break;
    }
    return {primary ? 0 : halfWidth, size.height() - bandHeight(size),
            primary ? halfWidth : size.width() - halfWidth, bandHeight(size)};
}

ToolWindowDragController::ToolWindowDragController(QWidget& target,
                                                   Resolver resolver,
                                                   DropHandler onDrop)
    : m_target{target}
    , m_resolver{std::move(resolver)}
    , m_onDrop{std::move(onDrop)}
    , m_overlay{new ToolWindowDropOverlay(target)}
{}

ToolWindowDragController::~ToolWindowDragController() = default;

void ToolWindowDragController::setAppearance(
    const core::ToolWindowAppearance& appearance)
{
    m_appearance = appearance;
}

void ToolWindowDragController::addHandle(QWidget* handle)
{
    if (handle != nullptr) { handle->installEventFilter(this); }
}

bool ToolWindowDragController::eventFilter(QObject* watched, QEvent* event)
{
    const auto* mouse = dynamic_cast<const QMouseEvent*>(event);
    if (mouse == nullptr) { return QObject::eventFilter(watched, event); }

    switch (event->type()) {
    case QEvent::MouseButtonPress:
        return press(watched, *mouse);
    case QEvent::MouseMove:
        return move(*mouse);
    case QEvent::MouseButtonRelease:
        return release(*mouse);
    case QEvent::MouseButtonDblClick:
        // ADS would float the area; double-clicking does nothing.
        return mouse->button() == Qt::LeftButton;
    default:
        break;
    }
    return QObject::eventFilter(watched, event);
}

bool ToolWindowDragController::press(QObject* watched, const QMouseEvent& event)
{
    if (event.button() != Qt::LeftButton) { return false; }
    m_dragged       = m_resolver(watched);
    m_pressPosition = event.globalPosition().toPoint();
    m_dragging      = false;
    return m_dragged.has_value();
}

bool ToolWindowDragController::move(const QMouseEvent& event)
{
    if (!m_dragged.has_value() || !event.buttons().testFlag(Qt::LeftButton)) {
        return false;
    }
    if (!m_dragging) {
        const auto distance =
            (event.globalPosition().toPoint() - m_pressPosition)
                .manhattanLength();
        if (distance < QApplication::startDragDistance()) { return true; }
        m_dragging = true;
        m_overlay->setGeometry(m_target.rect());
        m_overlay->raise();
        m_overlay->show();
    }
    m_overlay->setPlace(placeUnder(event), m_appearance);
    return true;
}

bool ToolWindowDragController::release(const QMouseEvent& event)
{
    if (event.button() != Qt::LeftButton || !m_dragged.has_value()) {
        return false;
    }
    const auto place = m_dragging ? placeUnder(event) : std::nullopt;
    const auto id    = *m_dragged;
    finish();

    if (place.has_value()) {
        // The move can destroy the handle that is receiving this event.
        QTimer::singleShot(0, this,
                           [this, id, place = *place] { m_onDrop(id, place); });
    }
    return true;
}

void ToolWindowDragController::finish()
{
    m_dragged.reset();
    m_dragging = false;
    if (m_overlay != nullptr) {
        m_overlay->setPlace({}, m_appearance);
        m_overlay->hide();
    }
}

std::optional<ToolWindowPlace> ToolWindowDragController::placeUnder(
    const QMouseEvent& event) const
{
    return dropPlaceAt(m_target.size(),
                       m_target.mapFromGlobal(event.globalPosition().toPoint()),
                       m_appearance);
}
