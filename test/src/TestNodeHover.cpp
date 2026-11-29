#include "ApplicationSetup.hpp"
#include "StrokeCountingPainter.hpp"
#include "TestGraphModel.hpp"

#include <QtNodes/internal/BasicGraphicsScene.hpp>
#include <QtNodes/internal/ConnectionGraphicsObject.hpp>
#include <QtNodes/internal/GroupGraphicsObject.hpp>
#include <QtNodes/internal/NodeGraphicsObject.hpp>
#include <QtNodes/internal/NodeGroup.hpp>

#include <catch2/catch.hpp>

#include <QGraphicsSceneHoverEvent>

#include <memory>
#include <vector>

using QtNodes::BasicGraphicsScene;
using QtNodes::ConnectionId;
using QtNodes::NodeGraphicsObject;
using QtNodes::NodeId;
using QtNodes::NodeRole;

namespace {
void sendHoverEnter(BasicGraphicsScene &scene, NodeGraphicsObject *item)
{
    QGraphicsSceneHoverEvent enter(QEvent::GraphicsSceneHoverEnter);
    enter.setPos(item->boundingRect().center());
    enter.setScenePos(item->mapToScene(enter.pos()));
    scene.sendEvent(item, &enter);
}
} // namespace

TEST_CASE("Hovering a node builds no connection strokes", "[ui][hover]")
{
    auto app = applicationSetup();

    TestGraphModel model;
    BasicGraphicsScene scene(model);

    auto painter = std::make_unique<StrokeCountingPainter>();
    auto *counter = painter.get();
    scene.setConnectionPainter(std::move(painter));

    NodeId const source = model.addNode("TestNode");
    NodeId const target = model.addNode("TestNode");
    model.setNodeData(target, NodeRole::Position, QPointF(300, 0));
    ConnectionId const connectionId{source, 0, target, 0};
    model.addConnection(connectionId);
    REQUIRE(scene.connectionGraphicsObject(connectionId) != nullptr);

    auto *item = scene.nodeGraphicsObject(source);
    REQUIRE(item != nullptr);

    counter->strokes = 0;
    sendHoverEnter(scene, item);

    CHECK(item->zValue() == 1.0);
    CHECK(counter->strokes == 0);
}

TEST_CASE("Hovering a node lowers the raised items that overlap it", "[ui][hover]")
{
    auto app = applicationSetup();

    TestGraphModel model;
    BasicGraphicsScene scene(model);

    NodeId const hovered = model.addNode("TestNode");
    NodeId const overlapping = model.addNode("TestNode");
    NodeId const distant = model.addNode("TestNode");
    model.setNodeData(overlapping, NodeRole::Position, QPointF(40, 20));
    model.setNodeData(distant, NodeRole::Position, QPointF(600, 600));
    ConnectionId const connectionId{hovered, 0, distant, 0};
    model.addConnection(connectionId);

    auto *hoveredItem = scene.nodeGraphicsObject(hovered);
    auto *overlappingItem = scene.nodeGraphicsObject(overlapping);
    auto *distantItem = scene.nodeGraphicsObject(distant);
    auto *connection = scene.connectionGraphicsObject(connectionId);
    REQUIRE(connection != nullptr);

    // A new group is locked and drawn above the nodes.
    std::vector<NodeGraphicsObject *> groupNodes{overlappingItem};
    auto group = scene.createGroup(groupNodes, QStringLiteral("Raised")).lock();
    REQUIRE(group);
    auto &groupItem = group->groupGraphicsObject();
    qreal const groupZ = groupItem.zValue();
    REQUIRE(groupZ > 0.0);

    overlappingItem->setZValue(1.0);
    distantItem->setZValue(1.0);
    connection->setZValue(1.0);

    sendHoverEnter(scene, hoveredItem);

    CHECK(hoveredItem->zValue() == 1.0);
    CHECK(overlappingItem->zValue() == 0.0);
    CHECK(connection->zValue() == 0.0);
    CHECK(distantItem->zValue() == 1.0);
    CHECK(groupItem.zValue() == groupZ);
}
