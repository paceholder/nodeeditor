#include "ApplicationSetup.hpp"
#include "TestDelegateModels.hpp"
#include "TestGraphModel.hpp"

#include <QtNodes/BasicGraphicsScene>
#include <QtNodes/DataFlowGraphModel>
#include <QtNodes/NodeDelegateModel>
#include <QtNodes/NodeDelegateModelRegistry>
#include <QtNodes/Definitions>

#include <catch2/catch_all.hpp>

using QtNodes::ConnectionId;
using QtNodes::DataFlowGraphModel;
using QtNodes::InvalidNodeId;
using QtNodes::NodeDelegateModel;
using QtNodes::NodeDelegateModelRegistry;
using QtNodes::NodeId;
using QtNodes::NodeRole;
using QtNodes::PortType;

namespace {

std::unique_ptr<NodeDelegateModel> createTestNode()
{
    return std::make_unique<StubDelegateModel>("TestNode", "Test Node", 2, 1);
}

} // namespace

TEST_CASE("DataFlowGraphModel basic functionality", "[dataflow]")
{
    auto app = applicationSetup();
    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel(createTestNode, "TestNode");

    DataFlowGraphModel model(registry);

    SECTION("Node creation with delegate")
    {
        CHECK(model.allNodeIds().empty());

        NodeId nodeId = model.addNode("TestNode");
        CHECK(nodeId != InvalidNodeId);
        CHECK(model.nodeExists(nodeId));
        CHECK(model.allNodeIds().size() == 1);

        // Check node data is properly set
        CHECK(model.nodeData(nodeId, NodeRole::Type).toString() == "TestNode");
        CHECK(model.nodeData(nodeId, NodeRole::Caption).toString() == "Test Node");
        CHECK(model.nodeData(nodeId, NodeRole::InPortCount).toUInt() == 2);
        CHECK(model.nodeData(nodeId, NodeRole::OutPortCount).toUInt() == 1);
    }

    SECTION("Invalid node type")
    {
        // Trying to create a node with unregistered type should fail
        // and return InvalidNodeId
        NodeId nodeId = model.addNode("NonExistentType");
        CHECK(nodeId == InvalidNodeId);
        CHECK_FALSE(model.nodeExists(nodeId));
    }

    SECTION("Registry access")
    {
        auto retrievedRegistry = model.dataModelRegistry();
        CHECK(retrievedRegistry == registry);
        CHECK(retrievedRegistry != nullptr);
    }
}

TEST_CASE("DataFlowGraphModel connections", "[dataflow]")
{
    auto app = applicationSetup();
    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel(createTestNode, "TestNode");

    DataFlowGraphModel model(registry);

    NodeId node1 = model.addNode("TestNode");
    NodeId node2 = model.addNode("TestNode");

    SECTION("Valid connection between delegate nodes")
    {
        ConnectionId connId{node1, 0, node2, 0};

        CHECK(model.connectionPossible(connId));
        model.addConnection(connId);
        CHECK(model.connectionExists(connId));

        auto connections = model.connections(node1, PortType::Out, 0);
        CHECK(connections.size() == 1);
        CHECK(connections.count(connId) == 1);
    }

    SECTION("Connection validation with port bounds")
    {
        // Valid ports (TestNode has 1 output, 2 inputs)
        ConnectionId validConn{node1, 0, node2, 0};
        CHECK(model.connectionPossible(validConn));

        ConnectionId validConn2{node1, 0, node2, 1};
        CHECK(model.connectionPossible(validConn2));

        // Invalid output port (only has port 0)
        ConnectionId invalidOut{node1, 1, node2, 0};
        CHECK_FALSE(model.connectionPossible(invalidOut));

        // Invalid input port (only has ports 0 and 1)
        ConnectionId invalidIn{node1, 0, node2, 2};
        CHECK_FALSE(model.connectionPossible(invalidIn));
    }

    SECTION("Loop connection between three nodes")
    {
      NodeId node3 = model.addNode("TestNode");

      ConnectionId connId12{node1, 0, node2, 0};

      CHECK(model.connectionPossible(connId12));
      model.addConnection(connId12);
      CHECK(model.connectionExists(connId12));

      ConnectionId connId23{node2, 0, node3, 0};

      CHECK(model.connectionPossible(connId23));
      model.addConnection(connId23);
      CHECK(model.connectionExists(connId23));

      ConnectionId connId31{node3, 0, node1, 0};

      CHECK_FALSE(model.connectionPossible(connId31));
      model.addConnection(connId31);
      CHECK(model.connectionExists(connId31));
    }
}

TEST_CASE("DataFlowGraphModel serialization support", "[dataflow]")
{
    auto app = applicationSetup();
    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel(createTestNode, "TestNode");

    DataFlowGraphModel model(registry);

    NodeId node1 = model.addNode("TestNode");
    NodeId node2 = model.addNode("TestNode");
    
    model.setNodeData(node1, NodeRole::Position, QPointF(0, 0));
    model.setNodeData(node2, NodeRole::Position, QPointF(100, 100));

    ConnectionId connId{node1, 0, node2, 0};
    model.addConnection(connId);

    SECTION("Save and load operations exist")
    {
        // These should not throw and should return valid JSON
        QJsonObject nodeJson = model.saveNode(node1);
        QJsonObject fullJson = model.save();
        
        // Basic validation that something was saved
        CHECK_FALSE(nodeJson.isEmpty());
        CHECK_FALSE(fullJson.isEmpty());
        CHECK(fullJson.contains("nodes"));
        CHECK(fullJson.contains("connections"));
    }
}

namespace {

/// The second input port is not visible.
class HiddenPortNode : public StubDelegateModel
{
public:
    HiddenPortNode()
        : StubDelegateModel("HiddenPortNode", "Hidden Port Node", 2, 1)
    {}

    bool portVisible(PortType type, QtNodes::PortIndex index) const override
    {
        return !(type == PortType::In && index == 1);
    }
};

} // namespace

TEST_CASE("Overlapping port hit areas pick the nearest visible port", "[graphics][ports]")
{
    auto app = applicationSetup();
    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel(createTestNode, "Test");
    registry->registerModel([] { return std::make_unique<HiddenPortNode>(); }, "Test");
    DataFlowGraphModel model(registry);
    QtNodes::BasicGraphicsScene scene(model);
    scene.setOrientation(Qt::Vertical);

    // Two inputs without captions or type names are only one port spacing apart.
    NodeId const id = model.addNode("TestNode");
    auto const &geometry = scene.nodeGeometry();
    QPointF const first = geometry.portPosition(id, PortType::In, 0);
    QPointF const second = geometry.portPosition(id, PortType::In, 1);
    QPointF const middle = (first + second) / 2;
    CHECK(geometry.checkPortHit(id, PortType::In, first) == 0);
    CHECK(geometry.checkPortHit(id, PortType::In, middle) == 0);
    CHECK(geometry.checkPortHit(id, PortType::In, middle + QPointF(1, 0)) == 1);
    CHECK(geometry.checkPortHit(id, PortType::In, second) == 1);
    CHECK(geometry.checkPortHit(id, PortType::In, second + QPointF(0, 100))
          == QtNodes::InvalidPortIndex);

    NodeId const hidden = model.addNode("HiddenPortNode");
    QPointF const hiddenPort = geometry.portPosition(hidden, PortType::In, 1);
    CHECK(geometry.checkPortHit(hidden, PortType::In, hiddenPort) == 0);
}

TEST_CASE("A port that is not visible keeps its place, is not hit and takes no connection",
          "[dataflow]")
{
    auto app = applicationSetup();
    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel([] { return std::make_unique<HiddenPortNode>(); }, "Test");
    DataFlowGraphModel model(registry);
    NodeId const a = model.addNode("HiddenPortNode");
    NodeId const b = model.addNode("HiddenPortNode");

    SECTION("The connection to a hidden port is not possible")
    {
        CHECK_FALSE(model.portVisible(b, PortType::In, 1));
        CHECK(model.portVisible(b, PortType::In, 0));
        CHECK_FALSE(model.connectionPossible({a, 0, b, 1}));
        CHECK(model.connectionPossible({a, 0, b, 0}));
    }

    SECTION("A hidden port is not hit and a visible port is")
    {
        QtNodes::BasicGraphicsScene scene(model);
        auto &geometry = scene.nodeGeometry();
        CHECK(geometry.checkPortHit(b, PortType::In, geometry.portPosition(b, PortType::In, 1))
              == QtNodes::InvalidPortIndex);
        CHECK(geometry.checkPortHit(b, PortType::In, geometry.portPosition(b, PortType::In, 0))
              == 0);
    }

    SECTION("A model that does not know the role keeps all ports visible")
    {
        TestGraphModel plain;
        NodeId const n = plain.addNode("Node");
        CHECK(plain.portVisible(n, PortType::In, 0));
        CHECK(plain.portVisible(n, PortType::Out, 0));
    }
}
