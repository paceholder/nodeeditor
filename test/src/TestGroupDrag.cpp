#include "ApplicationSetup.hpp"
#include "TestGraphModel.hpp"
#include "UITestHelper.hpp"

#include <QtNodes/BasicGraphicsScene>
#include <QtNodes/GraphicsView>
#include <QtNodes/internal/GroupGraphicsObject.hpp>
#include <QtNodes/internal/NodeGraphicsObject.hpp>
#include <QtNodes/internal/NodeGroup.hpp>

#include <catch2/catch.hpp>

#include <QTest>

using QtNodes::BasicGraphicsScene;
using QtNodes::GraphicsView;
using QtNodes::NodeGraphicsObject;
using QtNodes::NodeGroup;
using QtNodes::NodeId;
using QtNodes::NodeRole;

namespace {

/// A shown view with one unlocked group that holds node `member`, and node `outsider`
/// below the group.
struct GroupDragFixture
{
    TestGraphModel model;
    BasicGraphicsScene scene{model};
    GraphicsView view{&scene};
    NodeId member = QtNodes::InvalidNodeId;
    NodeId outsider = QtNodes::InvalidNodeId;
    std::shared_ptr<NodeGroup> group;

    GroupDragFixture()
    {
        view.resize(800, 600);
        view.show();
        REQUIRE(QTest::qWaitForWindowExposed(&view));

        member = model.addNode("TestNode");
        outsider = model.addNode("TestNode");
        model.setNodeData(outsider, NodeRole::Position, QPointF(0, 250));

        // No style is loaded in tests, so the default opacity is 0 and Qt would
        // skip the nodes when hit-testing the simulated mouse events.
        scene.nodeGraphicsObject(member)->setOpacity(1.0);
        scene.nodeGraphicsObject(outsider)->setOpacity(1.0);

        std::vector<NodeGraphicsObject *> nodes{scene.nodeGraphicsObject(member)};
        group = scene.createGroup(nodes, "Group").lock();
        REQUIRE(group);
        // A locked group does not take new nodes.
        group->groupGraphicsObject().lock(false);
        UITestHelper::waitForUI();
    }

    NodeGraphicsObject &outsiderObject() { return *scene.nodeGraphicsObject(outsider); }

    QPointF outsiderCenter() { return outsiderObject().sceneBoundingRect().center(); }

    /// Presses on the outsider and moves it so that it overlaps the member.
    QPointF pressAndMoveOntoGroup()
    {
        QPointF const start = outsiderCenter();
        QPointF const memberCenter = scene.nodeGraphicsObject(member)->sceneBoundingRect().center();
        QPointF const overGroup = memberCenter + QPointF(30, 30);

        UITestHelper::simulateMousePress(&view, start);
        UITestHelper::simulateMouseMove(&view, overGroup);

        REQUIRE(outsiderObject().sceneBoundingRect().intersects(
            group->groupGraphicsObject().sceneBoundingRect()));
        return overGroup;
    }
};

} // namespace

TEST_CASE("A node dragged over a group and released away from it stays out of the group",
          "[node-group][drag]")
{
    auto app = applicationSetup();
    GroupDragFixture f;

    QRectF const boxBefore = f.group->groupGraphicsObject().sceneBoundingRect();

    QPointF const overGroup = f.pressAndMoveOntoGroup();

    // One move takes the node far from the group.
    QPointF const away = overGroup + QPointF(450, 0);
    UITestHelper::simulateMouseMove(&f.view, away);
    REQUIRE_FALSE(f.outsiderObject().sceneBoundingRect().intersects(boxBefore));

    UITestHelper::simulateMouseRelease(&f.view, away);
    UITestHelper::waitForUI();

    CHECK(f.outsiderObject().nodeGroup().expired());
    CHECK(f.group->childNodes().size() == 1);
    CHECK(f.group->groupGraphicsObject().sceneBoundingRect() == boxBefore);
}

TEST_CASE("A node dragged over a group and released on it joins the group", "[node-group][drag]")
{
    auto app = applicationSetup();
    GroupDragFixture f;

    QPointF const overGroup = f.pressAndMoveOntoGroup();
    UITestHelper::simulateMouseRelease(&f.view, overGroup);
    UITestHelper::waitForUI();

    CHECK(f.outsiderObject().nodeGroup().lock() == f.group);
}

TEST_CASE("A group deleted while a node is dragged over it is not used at the release",
          "[node-group][drag][lifetime]")
{
    auto app = applicationSetup();
    GroupDragFixture f;

    QPointF const overGroup = f.pressAndMoveOntoGroup();

    // Removing the last node deletes the group.
    f.scene.removeNodeFromGroup(f.member);
    f.group.reset();
    REQUIRE(f.scene.groups().empty());

    UITestHelper::simulateMouseMove(&f.view, overGroup + QPointF(5, 5));
    UITestHelper::simulateMouseRelease(&f.view, overGroup + QPointF(5, 5));
    UITestHelper::waitForUI();

    CHECK(f.outsiderObject().nodeGroup().expired());
    CHECK(f.scene.groups().empty());
}
