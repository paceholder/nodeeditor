#pragma once

#include <QtNodes/AbstractConnectionPainter>

#include <QtGui/QPainterPath>

/// Draws a connection as a Bezier curve or as right-angle segments, with an arrow at the input.
///
/// The rules of this painter are its own: the route is a member, and the arrow is always at
/// the input end. A real application can read such rules from its model or a config file.
class ShapesConnectionPainter : public QtNodes::AbstractConnectionPainter
{
public:
    enum class Route { Bezier, Rectilinear };

    explicit ShapesConnectionPainter(Route route);

    void paint(QPainter *painter, QtNodes::ConnectionGraphicsObject const &cgo) const override;

    QPainterPath getPainterStroke(QtNodes::ConnectionGraphicsObject const &cgo) const override;

private:
    /// One path for drawing and for the hit area, so they always agree.
    QPainterPath path(QtNodes::ConnectionGraphicsObject const &cgo) const;

    void drawArrow(QPainter *painter, QPainterPath const &path, QColor const &color) const;

    Route _route;
};
