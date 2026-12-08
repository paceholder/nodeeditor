#include "ApplicationSetup.hpp"
#include "TestGraphModel.hpp"
#include "UITestHelper.hpp"

#include <QtNodes/internal/AbstractNodeGeometry.hpp>
#include <QtNodes/internal/BasicGraphicsScene.hpp>
#include <QtNodes/internal/ConnectionGraphicsObject.hpp>
#include <QtNodes/internal/GraphicsView.hpp>
#include <QtNodes/internal/NodeGraphicsObject.hpp>
#include <QtNodes/Definitions>

#include <catch2/catch_all.hpp>
#include <QSignalSpy>
#include <QUndoStack>

using QtNodes::BasicGraphicsScene;
using QtNodes::ConnectionId;
using QtNodes::GraphicsView;
using QtNodes::NodeGraphicsObject;
using QtNodes::NodeId;
using QtNodes::NodeRole;
using QtNodes::PortType;

namespace {

/// Counts how often the scene asks for the connections of one node.
class ConnectionLookupCountingModel : public TestGraphModel
{
public:
    std::unordered_set<ConnectionId> allConnectionIds(NodeId const nodeId) const override
    {
        if (nodeId == countedNodeId)
            ++lookups;

        return TestGraphModel::allConnectionIds(nodeId);
    }

    NodeId countedNodeId = QtNodes::InvalidNodeId;
    mutable int lookups = 0;
};

} // namespace

TEST_CASE("Interactive node drag syncs the model", "[ui][visual][drag]")
{
    auto app = applicationSetup();

    auto model = std::make_shared<TestGraphModel>();
    BasicGraphicsScene scene(*model);
    GraphicsView view(&scene);
    view.resize(800, 600);
    view.show();
    REQUIRE(QTest::qWaitForWindowExposed(&view));

    NodeId const nodeId = model->addNode("TestNode");
    model->setNodeData(nodeId, NodeRole::Position, QPointF(0, 0));
    UITestHelper::waitForUI();

    auto *item = scene.nodeGraphicsObject(nodeId);
    REQUIRE(item != nullptr);

    // No style is loaded in tests, so the default opacity is 0 and Qt would
    // skip the node when hit-testing the simulated mouse events.
    item->setOpacity(1.0);

    QPointF const start = item->mapToScene(item->boundingRect().center());
    QPointF const delta(60, 40);

    SECTION("Dragging writes the new position to the model and emits nodeMoved")
    {
        QSignalSpy movedSpy(&scene, &BasicGraphicsScene::nodeMoved);

        UITestHelper::simulateMouseDrag(&view, start, start + delta);

        CHECK(item->pos() == QPointF(0, 0) + delta);
        CHECK(model->nodeData(nodeId, NodeRole::Position).value<QPointF>() == item->pos());
        REQUIRE(movedSpy.count() == 1);
        CHECK(movedSpy.at(0).at(1).toPointF() == item->pos());
    }

    SECTION("A drag is a single undo step")
    {
        UITestHelper::simulateMouseDrag(&view, start, start + delta);
        REQUIRE(scene.undoStack().count() == 1);

        scene.undoStack().undo();
        CHECK(model->nodeData(nodeId, NodeRole::Position).value<QPointF>() == QPointF(0, 0));
        CHECK(item->pos() == QPointF(0, 0));

        scene.undoStack().redo();
        CHECK(model->nodeData(nodeId, NodeRole::Position).value<QPointF>() == delta);
        CHECK(item->pos() == delta);
    }

    SECTION("Two separate drags of the same node are two undo steps")
    {
        UITestHelper::simulateMouseDrag(&view, start, start + delta);
        QPointF const second = start + delta;
        UITestHelper::simulateMouseDrag(&view, second, second + delta);

        REQUIRE(scene.undoStack().count() == 2);
        CHECK(item->pos() == delta + delta);

        scene.undoStack().undo();
        CHECK(item->pos() == delta);
        CHECK(model->nodeData(nodeId, NodeRole::Position).value<QPointF>() == delta);

        scene.undoStack().undo();
        CHECK(item->pos() == QPointF(0, 0));
    }

    SECTION("One drag with many mouse moves is one undo step")
    {
        UITestHelper::simulateMousePress(&view, start);
        for (int i = 1; i <= 10; ++i) {
            UITestHelper::simulateMouseMove(&view, start + delta * (i / 10.0));
        }
        UITestHelper::simulateMouseRelease(&view, start + delta);

        CHECK(scene.undoStack().count() == 1);
        CHECK(item->pos() == delta);

        scene.undoStack().undo();
        CHECK(item->pos() == QPointF(0, 0));
    }

    SECTION("A click without movement leaves model and undo stack untouched")
    {
        UITestHelper::simulateMousePress(&view, start);
        UITestHelper::simulateMouseRelease(&view, start);

        CHECK(scene.undoStack().count() == 0);
        CHECK(model->nodeData(nodeId, NodeRole::Position).value<QPointF>() == QPointF(0, 0));
    }

    SECTION("A click after a position was set from code does not emit nodeMoved")
    {
        QSignalSpy movedSpy(&scene, &BasicGraphicsScene::nodeMoved);

        model->setNodeData(nodeId, NodeRole::Position, QPointF(0, 0));
        UITestHelper::simulateMousePress(&view, start);
        UITestHelper::simulateMouseRelease(&view, start);

        CHECK(movedSpy.count() == 0);
    }

    SECTION("All selected nodes are written back")
    {
        NodeId const other = model->addNode("TestNode");
        model->setNodeData(other, NodeRole::Position, QPointF(300, 0));
        UITestHelper::waitForUI();

        auto *otherItem = scene.nodeGraphicsObject(other);
        REQUIRE(otherItem != nullptr);
        otherItem->setOpacity(1.0);
        item->setSelected(true);
        otherItem->setSelected(true);

        UITestHelper::simulateMouseDrag(&view, start, start + delta);

        CHECK(model->nodeData(nodeId, NodeRole::Position).value<QPointF>() == item->pos());
        CHECK(model->nodeData(other, NodeRole::Position).value<QPointF>() == otherItem->pos());
        CHECK(otherItem->pos() == QPointF(300, 0) + delta);
        CHECK(scene.undoStack().count() == 1);
    }
}

TEST_CASE("A node drag moves the connections of the node once per mouse move", "[ui][visual][drag]")
{
    auto app = applicationSetup();

    ConnectionLookupCountingModel model;
    BasicGraphicsScene scene(model);
    GraphicsView view(&scene);
    view.resize(800, 600);
    view.show();
    REQUIRE(QTest::qWaitForWindowExposed(&view));

    NodeId const source = model.addNode("TestNode");
    NodeId const target = model.addNode("TestNode");
    model.setNodeData(target, NodeRole::Position, QPointF(300, 0));
    model.addConnection(ConnectionId{source, 0, target, 0});
    UITestHelper::waitForUI();

    auto *item = scene.nodeGraphicsObject(source);
    REQUIRE(item != nullptr);
    item->setOpacity(1.0);

    auto *connection = scene.connectionGraphicsObject(ConnectionId{source, 0, target, 0});
    REQUIRE(connection != nullptr);

    QPointF const start = item->mapToScene(item->boundingRect().center());
    QPointF const delta(0, 40);

    int lookups = -1;
    bool connectionFollows = false;

    // The release moves the connections again. Check them before the release.
    auto dragOneMove = [&] {
        UITestHelper::simulateMousePress(&view, start);

        model.countedNodeId = source;
        model.lookups = 0;
        UITestHelper::simulateMouseMove(&view, start + delta);
        lookups = model.lookups;
        model.countedNodeId = QtNodes::InvalidNodeId;

        QPointF const port = scene.nodeGeometry().portScenePosition(source,
                                                                    PortType::Out,
                                                                    0,
                                                                    item->sceneTransform());
        connectionFollows = connection->mapToScene(connection->endPoint(PortType::Out)) == port;

        UITestHelper::simulateMouseRelease(&view, start + delta);
    };

    SECTION("With grouping enabled")
    {
        scene.setGroupingEnabled(true);
        dragOneMove();

        CHECK(item->pos() == delta);
        CHECK(connectionFollows);
        CHECK(lookups == 1);
    }

    SECTION("With grouping disabled")
    {
        scene.setGroupingEnabled(false);
        dragOneMove();

        CHECK(item->pos() == delta);
        CHECK(connectionFollows);
        CHECK(lookups == 1);
    }
}
