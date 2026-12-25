#include "AbstractNodeGeometry.hpp"

#include "AbstractGraphModel.hpp"
#include "StyleCollection.hpp"

#include <QMargins>

namespace QtNodes {

AbstractNodeGeometry::AbstractNodeGeometry(AbstractGraphModel &graphModel)
    : _graphModel(graphModel)
{
    //
}

QPointF AbstractNodeGeometry::portScenePosition(NodeId const nodeId,
                                                PortType const portType,
                                                PortIndex const index,
                                                QTransform const &t) const
{
    QPointF result = portPosition(nodeId, portType, index);

    return t.map(result);
}

void AbstractNodeGeometry::storeSize(NodeId const nodeId, QSize const &size) const
{
    if (_graphModel.nodeData<QSize>(nodeId, NodeRole::Size) != size)
        _graphModel.setNodeData(nodeId, NodeRole::Size, size);
}

PortIndex AbstractNodeGeometry::checkPortHit(NodeId const nodeId,
                                             PortType const portType,
                                             QPointF const nodePoint) const
{
    double const tolerance = 2.0 * StyleCollection::nodeStyle().ConnectionPointDiameter;
    if (portType == PortType::None || tolerance <= 0.0)
        return InvalidPortIndex;

    PortIndex result = InvalidPortIndex;
    double bestDistanceSquared = tolerance * tolerance;
    size_t const n = _graphModel.nodeData<unsigned int>(nodeId,
                                                        (portType == PortType::Out)
                                                            ? NodeRole::OutPortCount
                                                            : NodeRole::InPortCount);

    for (unsigned int portIndex = 0; portIndex < n; ++portIndex) {
        if (!_graphModel.portVisible(nodeId, portType, portIndex))
            continue;

        QPointF const delta = portPosition(nodeId, portType, portIndex) - nodePoint;
        double const distanceSquared = QPointF::dotProduct(delta, delta);
        if (distanceSquared < bestDistanceSquared) {
            result = portIndex;
            bestDistanceSquared = distanceSquared;
            if (distanceSquared == 0.0)
                break;
        }
    }

    return result;
}

} // namespace QtNodes
