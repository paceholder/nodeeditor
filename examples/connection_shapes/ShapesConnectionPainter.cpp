#include "ShapesConnectionPainter.hpp"

#include <QtNodes/BasicGraphicsScene>
#include <QtNodes/ConnectionStyle>
#include <QtNodes/StyleCollection>
#include <QtNodes/internal/ConnectionGraphicsObject.hpp>
#include <QtNodes/internal/ConnectionState.hpp>

#include <QtCore/QLineF>
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>

using QtNodes::ConnectionGraphicsObject;
using QtNodes::PortType;

namespace {

/// Length of the straight piece at each port of a rectilinear route.
constexpr qreal stub = 20.0;

/// Size of the arrow head.
constexpr qreal arrowLength = 12.0;
constexpr qreal arrowHalfWidth = 5.0;

/// Ports sit on the edge of the node. The tip stops before the port point, so that the node,
/// which is drawn above the connection, does not hide it.
constexpr qreal tipGap = 5.0;

/// Right-angle route for a horizontal layout: data flows to the right.
/// Three segments when the input is right of the output, five when it is behind it.
QPolygonF rectilinearPoints(QPointF const out, QPointF const in)
{
    QPolygonF points;
    points << out;

    if (in.x() - out.x() >= 2 * stub) {
        qreal const midX = (out.x() + in.x()) / 2;
        points << QPointF(midX, out.y()) << QPointF(midX, in.y());
    } else {
        qreal const midY = (out.y() + in.y()) / 2;
        points << QPointF(out.x() + stub, out.y()) << QPointF(out.x() + stub, midY)
               << QPointF(in.x() - stub, midY) << QPointF(in.x() - stub, in.y());
    }

    points << in;
    return points;
}

/// Swaps x and y. A vertical layout is a horizontal one with the axes swapped.
QPointF transposed(QPointF const p)
{
    return {p.y(), p.x()};
}

} // namespace

ShapesConnectionPainter::ShapesConnectionPainter(Route route)
    : _route(route)
{}

QPainterPath ShapesConnectionPainter::path(ConnectionGraphicsObject const &cgo) const
{
    QPointF const out = cgo.endPoint(PortType::Out);
    QPointF const in = cgo.endPoint(PortType::In);

    if (_route == Route::Bezier) {
        auto const [c1, c2] = cgo.pointsC1C2();

        QPainterPath result(out);
        result.cubicTo(c1, c2, in);
        return result;
    }

    bool const vertical = cgo.nodeScene()->orientation() == Qt::Vertical;

    QPolygonF points = vertical ? rectilinearPoints(transposed(out), transposed(in))
                                : rectilinearPoints(out, in);
    if (vertical) {
        for (QPointF &p : points)
            p = transposed(p);
    }

    QPainterPath result;
    result.addPolygon(points);
    return result;
}

void ShapesConnectionPainter::paint(QPainter *painter, ConnectionGraphicsObject const &cgo) const
{
    auto const &style = QtNodes::StyleCollection::connectionStyle();

    QPainterPath const route = path(cgo);

    painter->setBrush(Qt::NoBrush);

    // A drag in progress: one end follows the mouse.
    if (cgo.connectionState().requiresPort()) {
        QPen pen(style.constructionColor(), style.constructionLineWidth(), Qt::DashLine);
        painter->setPen(pen);
        painter->drawPath(route);
        drawArrow(painter, route, style.constructionColor());
        return;
    }

    bool const selected = cgo.isSelected();

    // Halo behind the line.
    if (selected || cgo.connectionState().hovered()) {
        QColor const halo = selected ? style.selectedHaloColor() : style.hoveredColor();
        painter->setPen(QPen(halo, 2 * style.lineWidth()));
        painter->drawPath(route);
    }

    QColor const color = selected ? style.selectedColor() : style.normalColor();
    painter->setPen(QPen(color, style.lineWidth()));
    painter->drawPath(route);

    drawArrow(painter, route, color);
}

void ShapesConnectionPainter::drawArrow(QPainter *painter,
                                        QPainterPath const &route,
                                        QColor const &color) const
{
    if (route.length() < arrowLength + tipGap)
        return;

    // The tip and the base of the arrow are both points of the path. So the arrow follows the
    // last visible piece of the route, also where a curve bends right before the port. The
    // tangent at the very end would be horizontal for the default curve.
    qreal const length = route.length();
    QPointF const tip = route.pointAtPercent(route.percentAtLength(length - tipGap));
    QPointF const base = route.pointAtPercent(route.percentAtLength(length - tipGap - arrowLength));

    QLineF const axis(base, tip);
    if (axis.length() < 1.0)
        return;

    QPointF const direction = (tip - base) / axis.length();
    QPointF const normal(-direction.y(), direction.x());

    QPolygonF arrow;
    arrow << tip << base + arrowHalfWidth * normal << base - arrowHalfWidth * normal;

    painter->setPen(Qt::NoPen);
    painter->setBrush(color);
    painter->drawPolygon(arrow);
}

QPainterPath ShapesConnectionPainter::getPainterStroke(ConnectionGraphicsObject const &cgo) const
{
    // Wide enough for the arrow head.
    QPainterPathStroker stroker;
    stroker.setWidth(2 * arrowHalfWidth + 2);
    return stroker.createStroke(path(cgo));
}
