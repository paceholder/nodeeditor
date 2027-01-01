#include "AbstractConnectionPainter.hpp"

#include "ConnectionGraphicsObject.hpp"
#include "ConnectionStyle.hpp"
#include "StyleCollection.hpp"

#include <QtGui/QPainterPath>
#include <QtGui/QPen>

namespace QtNodes {

void AbstractConnectionPainter::paintMinimal(QPainter *painter,
                                             ConnectionGraphicsObject const &cgo) const
{
    auto const controlPoints = cgo.pointsC1C2();
    QPainterPath path(cgo.out());
    path.cubicTo(controlPoints.first, controlPoints.second, cgo.in());

    // A cosmetic pen keeps its width at every zoom.
    QPen pen(StyleCollection::connectionStyle().normalColor(), 1.0);
    pen.setCosmetic(true);

    painter->setPen(pen);
    painter->setBrush(Qt::NoBrush);
    painter->drawPath(path);
}

} // namespace QtNodes
