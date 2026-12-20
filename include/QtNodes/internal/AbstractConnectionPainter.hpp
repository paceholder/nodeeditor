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

    /// Paints the connection in a view at `DetailLevel::Minimal`, such as a minimap. The default
    /// is a thin curve.
    virtual void paintMinimal(QPainter *painter, ConnectionGraphicsObject const &cgo) const;
};
} // namespace QtNodes
