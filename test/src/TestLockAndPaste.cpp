#include "ApplicationSetup.hpp"
#include "LockableModel.hpp"
#include "TestDataFlowNodes.hpp"
#include "TestGraphModel.hpp"

#include <QtNodes/BasicGraphicsScene>
#include <QtNodes/ConnectionIdUtils>
#include <QtNodes/DataFlowGraphModel>
#include <QtNodes/NodeDelegateModelRegistry>
#include <QtNodes/internal/AbstractNodeGeometry.hpp>
#include <QtNodes/internal/ConnectionGraphicsObject.hpp>
#include <QtNodes/internal/NodeGraphicsObject.hpp>

#include <catch2/catch_all.hpp>

#include <QJsonDocument>
#include <QMetaMethod>

using QtNodes::BasicGraphicsScene;
using QtNodes::ConnectionId;
using QtNodes::DataFlowGraphModel;
using QtNodes::NodeDelegateModelRegistry;
using QtNodes::NodeFlag;
using QtNodes::NodeId;
using QtNodes::NodeRole;
using QtNodes::PortType;

namespace {

/// Counts the listeners of the signal for the lock state of a node.
class FlagsReceiversModel : public LockableModel<TestGraphModel>
{
public:
    int flagsReceivers() const
    {
        QByteArray const signal
            = "2" + QMetaMethod::fromSignal(&TestGraphModel::nodeFlagsUpdated).methodSignature();
        return receivers(signal.constData());
    }
};

QPointF connectionEnd(BasicGraphicsScene &scene, ConnectionId const &id, PortType portType)
{
    auto *cgo = scene.connectionGraphicsObject(id);
    REQUIRE(cgo != nullptr);
    return cgo->mapToScene(cgo->endPoint(portType));
}

QPointF portOnScene(BasicGraphicsScene &scene, NodeId id, PortType portType)
{
    auto *node = scene.nodeGraphicsObject(id);
    REQUIRE(node != nullptr);
    return scene.nodeGeometry().portScenePosition(id, portType, 0, node->sceneTransform());
}

} // namespace

TEST_CASE("A model-locked node moved from code keeps its connections attached", "[node-lock]")
{
    auto app = applicationSetup();
    LockableModel<TestGraphModel> model;
    BasicGraphicsScene scene(model);

    NodeId const a = model.addNode("TestNode");
    NodeId const b = model.addNode("TestNode");
    model.setNodeData(b, NodeRole::Position, QPointF(300, 0));
    ConnectionId const c{a, 0, b, 0};
    model.addConnection(c);

    model.setLocked(a, true);
    model.setNodeData(a, NodeRole::Position, QPointF(0, 200));

    CHECK(connectionEnd(scene, c, PortType::Out) == portOnScene(scene, a, PortType::Out));

    // The lock still keeps the node in place for the mouse.
    auto *item = scene.nodeGraphicsObject(a);
    CHECK_FALSE(item->flags().testFlag(QGraphicsItem::ItemIsMovable));
    CHECK_FALSE(item->flags().testFlag(QGraphicsItem::ItemIsSelectable));
}

