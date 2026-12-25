#pragma once

#include "Export.hpp"

#include <QtGui/QPainter>

class QPainter;

namespace QtNodes {

class ConnectionGraphicsObject;

/// Class enables custom painting for connections.
class NODE_EDITOR_PUBLIC AbstractConnectionPainter
{
public:
    virtual ~AbstractConnectionPainter() = default;

    /**
     * Reimplement this function in order to have a custom connection painting.
     */
    virtual void paint(QPainter *painter, ConnectionGraphicsObject const &cgo) const = 0;

    virtual QPainterPath getPainterStroke(ConnectionGraphicsObject const &cgo) const = 0;
};

/// Optional interface for painters that can bound a connection without building its stroke.
class NODE_EDITOR_PUBLIC ConnectionPainterBounds
{
public:
    virtual ~ConnectionPainterBounds() = default;

    /// Return a rectangle in item coordinates containing the drawing and the entire hit area.
    virtual QRectF getPainterBounds(ConnectionGraphicsObject const &cgo) const = 0;
};
} // namespace QtNodes
