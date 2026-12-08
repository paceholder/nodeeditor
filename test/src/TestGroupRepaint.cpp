#include "ApplicationSetup.hpp"
#include "TestGraphModel.hpp"
#include "UITestHelper.hpp"

#include <QtNodes/BasicGraphicsScene>
#include <QtNodes/GraphicsView>
#include <QtNodes/internal/GroupGraphicsObject.hpp>
#include <QtNodes/internal/NodeGraphicsObject.hpp>
#include <QtNodes/internal/NodeGroup.hpp>

#include <catch2/catch_all.hpp>

#include <QEvent>
#include <QTest>

using QtNodes::BasicGraphicsScene;
using QtNodes::ConnectionId;
using QtNodes::GraphicsView;
using QtNodes::NodeGraphicsObject;
using QtNodes::NodeId;
using QtNodes::NodeRole;

namespace {

/// Counts the paint events of a widget.
class PaintCounter : public QObject
{
public:
    int paints = 0;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() == QEvent::Paint)
            ++paints;
        return QObject::eventFilter(watched, event);
    }
};

bool groupContains(QtNodes::GroupGraphicsObject &group, NodeGraphicsObject &node)
{
    return group.sceneBoundingRect().contains(node.sceneBoundingRect());
}

} // namespace

TEST_CASE("An idle view with a node group does not repaint", "[node-group][paint]")
{
    auto app = applicationSetup();
    TestGraphModel model;
    BasicGraphicsScene scene(model);
    GraphicsView view(&scene);
    view.resize(800, 600);
    view.show();
    REQUIRE(QTest::qWaitForWindowExposed(&view));

    NodeId const a = model.addNode("TestNode");
    NodeId const b = model.addNode("TestNode");
    model.setNodeData(b, NodeRole::Position, QPointF(250, 0));
    model.addConnection(ConnectionId{a, 0, b, 0});

    std::vector<NodeGraphicsObject *> nodes{scene.nodeGraphicsObject(a),
                                            scene.nodeGraphicsObject(b)};
    REQUIRE_FALSE(scene.createGroup(nodes, "Group").expired());
    UITestHelper::waitForUI(100);

    PaintCounter counter;
    view.viewport()->installEventFilter(&counter);
    UITestHelper::waitForUI(300);

    CHECK(counter.paints == 0);
}

TEST_CASE("The box of a group follows its nodes when they move, join or leave", "[node-group]")
{
    auto app = applicationSetup();
    TestGraphModel model;
    BasicGraphicsScene scene(model);

    NodeId const a = model.addNode("TestNode");
    NodeId const b = model.addNode("TestNode");
    NodeId const c = model.addNode("TestNode");
    model.setNodeData(b, NodeRole::Position, QPointF(250, 0));
    model.setNodeData(c, NodeRole::Position, QPointF(0, 600));

    auto *nodeA = scene.nodeGraphicsObject(a);
    auto *nodeB = scene.nodeGraphicsObject(b);
    auto *nodeC = scene.nodeGraphicsObject(c);

    std::vector<NodeGraphicsObject *> nodes{nodeA, nodeB};
    auto group = scene.createGroup(nodes, "Group").lock();
    REQUIRE(group);
    auto &box = group->groupGraphicsObject();

    CHECK(groupContains(box, *nodeA));
    CHECK(groupContains(box, *nodeB));
    CHECK_FALSE(groupContains(box, *nodeC));

    model.setNodeData(b, NodeRole::Position, QPointF(900, 400));
    CHECK(groupContains(box, *nodeB));

    scene.addNodeToGroup(c, group->id());
    CHECK(groupContains(box, *nodeC));

    scene.removeNodeFromGroup(c);
    CHECK_FALSE(groupContains(box, *nodeC));
}

TEST_CASE("The box of a group follows a node that changes its size", "[node-group]")
{
    auto app = applicationSetup();
    TestGraphModel model;
    BasicGraphicsScene scene(model);

    NodeId const a = model.addNode("TestNode");
    NodeId const b = model.addNode("TestNode");
    model.setNodeData(b, NodeRole::Position, QPointF(250, 0));

    auto *nodeB = scene.nodeGraphicsObject(b);
    std::vector<NodeGraphicsObject *> nodes{scene.nodeGraphicsObject(a), nodeB};
    auto group = scene.createGroup(nodes, "Group").lock();
    REQUIRE(group);
    auto &box = group->groupGraphicsObject();

    qreal const widthBefore = nodeB->sceneBoundingRect().width();

    // A longer caption makes the node wider.
    model.setNodeData(b, NodeRole::Caption, QString(60, 'W'));
    Q_EMIT model.nodeUpdated(b);

    REQUIRE(nodeB->sceneBoundingRect().width() > widthBefore);
    CHECK(groupContains(box, *nodeB));
}
