#pragma once

#include <QtNodes/internal/AbstractConnectionPainter.hpp>
#include <QtNodes/internal/ConnectionGraphicsObject.hpp>

#include <QPainter>
#include <QPainterPath>
#include <QPainterPathStroker>

/// A connection painter that counts its strokes.
/// Qt asks for the stroke each time it tests the shape of a connection,
/// for example in collidingItems() or in a hit test.
class StrokeCountingPainter : public QtNodes::AbstractConnectionPainter
{
public:
    void paint(QPainter *painter, QtNodes::ConnectionGraphicsObject const &cgo) const override
    {
        painter->drawLine(cgo.endPoint(QtNodes::PortType::Out), cgo.endPoint(QtNodes::PortType::In));
    }

    QPainterPath getPainterStroke(QtNodes::ConnectionGraphicsObject const &cgo) const override
    {
        ++strokes;

        QPainterPath path(cgo.endPoint(QtNodes::PortType::Out));
        path.lineTo(cgo.endPoint(QtNodes::PortType::In));

        QPainterPathStroker stroker;
        stroker.setWidth(10.0);
        return stroker.createStroke(path);
    }

    mutable int strokes = 0;
};
