#pragma once

#include <QtGui/QPainter>
#include <QtGui/QPainterPath>

#include "AbstractConnectionPainter.hpp"
#include "Definitions.hpp"

namespace QtNodes {

class ConnectionGeometry;
class ConnectionGraphicsObject;
class ConnectionStyle;

class NODE_EDITOR_PUBLIC DefaultConnectionPainter : public AbstractConnectionPainter
{
public:
    void paint(QPainter *painter, ConnectionGraphicsObject const &cgo) const override;
    QPainterPath getPainterStroke(ConnectionGraphicsObject const &cgo) const override;

    /// Margin around the default curve's control points for drawing and picking.
    static double boundsPadding(ConnectionStyle const &style);

private:
    QPainterPath cubicPath(ConnectionGraphicsObject const &connection) const;
    void drawSketchLine(QPainter *painter, ConnectionGraphicsObject const &cgo) const;
    void drawHoveredOrSelected(QPainter *painter, ConnectionGraphicsObject const &cgo) const;
    void drawNormalLine(QPainter *painter, ConnectionGraphicsObject const &cgo) const;
#ifdef NODE_DEBUG_DRAWING
    void debugDrawing(QPainter *painter, ConnectionGraphicsObject const &cgo) const;
#endif
};

} // namespace QtNodes
