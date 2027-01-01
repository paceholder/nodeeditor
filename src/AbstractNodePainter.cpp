#include "AbstractNodePainter.hpp"

#include "AbstractGraphModel.hpp"
#include "AbstractNodeGeometry.hpp"
#include "BasicGraphicsScene.hpp"
#include "NodeGraphicsObject.hpp"
#include "NodeStyle.hpp"

#include <QtCore/QJsonDocument>
#include <QtGui/QPen>

namespace QtNodes {

void AbstractNodePainter::paintMinimal(QPainter *painter, NodeGraphicsObject const &ngo) const
{
    NodeId const nodeId = ngo.nodeId();
    NodeStyle const style(
        QJsonDocument::fromVariant(ngo.graphModel().nodeData(nodeId, NodeRole::Style)).object());

    // A cosmetic pen keeps its width at every zoom.
    QPen pen(style.NormalBoundaryColor, 1.0);
    pen.setCosmetic(true);

    painter->setPen(pen);
    painter->setBrush(style.GradientColor1);
    painter->drawRect(QRectF(QPointF(0, 0), ngo.nodeScene()->nodeGeometry().size(nodeId)));
}

} // namespace QtNodes
