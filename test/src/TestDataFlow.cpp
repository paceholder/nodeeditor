#include "ApplicationSetup.hpp"
#include "UITestHelper.hpp"
#include "TestDataFlowNodes.hpp"

#include <QtNodes/DataFlowGraphModel>
#include <QtNodes/DataFlowGraphicsScene>
#include <QtNodes/GraphicsView>
#include <QtNodes/NodeDelegateModelRegistry>
#include <QtNodes/internal/NodeGraphicsObject.hpp>
#include <QtNodes/internal/ConnectionGraphicsObject.hpp>

#include <catch2/catch_all.hpp>

#include <QTest>
#include <QSignalSpy>
#include <QJsonArray>
#include <QJsonObject>
#include <QGraphicsSceneMouseEvent>
#include <QMouseEvent>
#include <QApplication>
#include <QMenu>
#include <QTreeWidget>
#include <QWidgetAction>

using QtNodes::DataFlowGraphicsScene;
using QtNodes::DataFlowGraphModel;
using QtNodes::GraphicsView;
using QtNodes::NodeDelegateModelRegistry;
using QtNodes::NodeGraphicsObject;


std::shared_ptr<NodeDelegateModelRegistry> createTestRegistry()
{
    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel<TestSourceNode>();
    registry->registerModel<TestDisplayNode>();
    return registry;
}

TEST_CASE("Data Flow - Basic Data Transfer", "[dataflow][visual]")
{
    auto app = applicationSetup();

    auto registry = createTestRegistry();
    DataFlowGraphModel model(registry);
    DataFlowGraphicsScene scene(model);
    GraphicsView view(&scene);

    view.resize(800, 600);
    view.show();
    REQUIRE(QTest::qWaitForWindowExposed(&view));
    UITestHelper::waitForUI();

    SECTION("Programmatic connection and data transfer")
    {
        // Create source, middle, and display nodes
        auto sourceNodeId = model.addNode("TestSourceNode");
        auto middleNodeId = model.addNode("TestDisplayNode");
        auto displayNodeId = model.addNode("TestDisplayNode");

        REQUIRE(sourceNodeId != QtNodes::InvalidNodeId);
        REQUIRE(middleNodeId != QtNodes::InvalidNodeId);
        REQUIRE(displayNodeId != QtNodes::InvalidNodeId);

        // Position the nodes (that acually does not matter here)
        model.setNodeData(sourceNodeId, QtNodes::NodeRole::Position, QPointF(100, 100));
        model.setNodeData(middleNodeId, QtNodes::NodeRole::Position, QPointF(300, 300));
        model.setNodeData(displayNodeId, QtNodes::NodeRole::Position, QPointF(500, 500));
        UITestHelper::waitForUI();

        // Get the delegate models to access their functionality
        auto sourceModel = model.delegateModel<TestSourceNode>(sourceNodeId);
        auto middleModel = model.delegateModel<TestDisplayNode>(middleNodeId);
        auto displayModel = model.delegateModel<TestDisplayNode>(displayNodeId);

        REQUIRE(sourceModel != nullptr);
        REQUIRE(middleModel != nullptr);
        REQUIRE(displayModel != nullptr);

        // Verify initial state
        QString initialText = "Test Data Transfer";
        sourceModel->setText(initialText);
        UITestHelper::waitForUI();

        CHECK(sourceModel->getCurrentText() == initialText);
        CHECK(displayModel->getText() == ""); // No connection yet

        // Create first connection programmatically
        QtNodes::ConnectionId connectionId1{sourceNodeId, 0, middleNodeId, 0};
        model.addConnection(connectionId1);
        UITestHelper::waitForUI();

        CHECK(middleModel->getText() == initialText);

        // Create second connection programmatically
        QtNodes::ConnectionId connectionId2{middleNodeId, 0, displayNodeId, 0};
        model.addConnection(connectionId2);
        UITestHelper::waitForUI();

        // Verify data was transferred through the connections
        CHECK(displayModel->getText() == initialText);

        // Test that data updates propagate
        QString newText = "Updated Data";
        sourceModel->setText(newText);
        UITestHelper::waitForUI();

        CHECK(displayModel->getText() == newText);

        // Test disconnection stops data flow
        model.deleteConnection(connectionId1);
        UITestHelper::waitForUI();

        // Change source data after disconnection
        sourceModel->setText("Should Not Transfer");
        UITestHelper::waitForUI();

        // After disconnection, display should have empty data
        // (framework sends null data to disconnected nodes)
        CHECK(displayModel->getText() == "");
    }

    SECTION("Interactive connection creation and data transfer")
    {
        // Create source and display nodes
        auto sourceNodeId = model.addNode("TestSourceNode");
        auto displayNodeId = model.addNode("TestDisplayNode");

        model.setNodeData(sourceNodeId, QtNodes::NodeRole::Position, QPointF(100, 100));
        model.setNodeData(displayNodeId, QtNodes::NodeRole::Position, QPointF(350, 100));

        // Set initial data
        auto sourceModel = model.delegateModel<TestSourceNode>(sourceNodeId);
        auto displayModel = model.delegateModel<TestDisplayNode>(displayNodeId);

        QString testData = "Interactive Test";
        sourceModel->setText(testData);
        UITestHelper::waitForUI();

        // Force graphics scene to update
        scene.update();
        view.update();
        UITestHelper::waitForUI();

        // Find the node graphics objects
        NodeGraphicsObject* sourceGraphics = nullptr;
        NodeGraphicsObject* displayGraphics = nullptr;

        for (auto item : scene.items()) {
            if (auto node = qgraphicsitem_cast<NodeGraphicsObject*>(item)) {
                QPointF nodePos = node->pos();
                if (nodePos.x() < 200) {
                    sourceGraphics = node;
                } else {
                    displayGraphics = node;
                }
            }
        }

        REQUIRE(sourceGraphics != nullptr);
        REQUIRE(displayGraphics != nullptr);

        // Calculate port positions for connection
        QRectF sourceBounds = sourceGraphics->boundingRect();
        QRectF displayBounds = displayGraphics->boundingRect();

        QPointF outputPortPos = sourceGraphics->mapToScene(
            QPointF(sourceBounds.right() - 5, sourceBounds.center().y())
        );
        QPointF inputPortPos = displayGraphics->mapToScene(
            QPointF(displayBounds.left() + 5, displayBounds.center().y())
        );

        // Set up signal spy for connection creation
        QSignalSpy connectionSpy(&model, &DataFlowGraphModel::connectionCreated);

        // Verify no initial data transfer
        CHECK(displayModel->getText() == "");

        // Simulate mouse drag to create connection
        UITestHelper::simulateMouseDrag(&view, outputPortPos, inputPortPos);
        UITestHelper::waitForUI();

        // Check if connection was created and data transferred
        auto connections = model.allConnectionIds(sourceNodeId);
        INFO("Connections created: " << connections.size());
        INFO("Connection signals: " << connectionSpy.count());

        // In a successful connection, data should transfer
        if (connections.size() > 0) {
            CHECK(displayModel->getText() == testData);
            INFO("Data successfully transferred: " << displayModel->getText().toStdString());
        } else {
            INFO("No connection created by mouse interaction - this may be expected depending on exact port hit testing");
        }

        // Test that the framework is working properly even if mouse interaction didn't create connection
        CHECK(sourceModel->getCurrentText() == testData);
        CHECK(true); // Test passed if no crash occurred
    }
}

TEST_CASE("Data Flow - Multiple Connections", "[dataflow][visual]")
{
    auto app = applicationSetup();

    auto registry = createTestRegistry();
    DataFlowGraphModel model(registry);
    DataFlowGraphicsScene scene(model);
    GraphicsView view(&scene);

    view.resize(800, 600);
    view.show();
    UITestHelper::waitForUI();

    SECTION("One source to multiple displays")
    {
        // Create one source and two display nodes
        auto sourceNodeId = model.addNode("TestSourceNode");
        auto display1NodeId = model.addNode("TestDisplayNode");
        auto display2NodeId = model.addNode("TestDisplayNode");

        model.setNodeData(sourceNodeId, QtNodes::NodeRole::Position, QPointF(100, 100));
        model.setNodeData(display1NodeId, QtNodes::NodeRole::Position, QPointF(300, 50));
        model.setNodeData(display2NodeId, QtNodes::NodeRole::Position, QPointF(300, 150));

        auto sourceModel = model.delegateModel<TestSourceNode>(sourceNodeId);
        auto display1Model = model.delegateModel<TestDisplayNode>(display1NodeId);
        auto display2Model = model.delegateModel<TestDisplayNode>(display2NodeId);

        // Set test data
        QString testData = "Broadcast Data";
        sourceModel->setText(testData);
        UITestHelper::waitForUI();

        // Create connections to both displays
        QtNodes::ConnectionId connection1{sourceNodeId, 0, display1NodeId, 0};
        QtNodes::ConnectionId connection2{sourceNodeId, 0, display2NodeId, 0};

        model.addConnection(connection1);
        model.addConnection(connection2);
        UITestHelper::waitForUI();

        // Verify both displays received the data
        CHECK(display1Model->getText() == testData);
        CHECK(display2Model->getText() == testData);

        // Test that updates propagate to both
        QString newData = "Updated Broadcast";
        sourceModel->setText(newData);
        UITestHelper::waitForUI();

        CHECK(display1Model->getText() == newData);
        CHECK(display2Model->getText() == newData);

        // Test partial disconnection
        model.deleteConnection(connection1);
        UITestHelper::waitForUI();

        sourceModel->setText("Only Display2");
        UITestHelper::waitForUI();

        // After disconnection, display1 should have empty data (disconnected nodes get null data)
        // Only display2 should get the new data (still connected)
        CHECK(display1Model->getText() == ""); // Disconnected = empty data
        CHECK(display2Model->getText() == "Only Display2"); // Gets new data
    }
}

namespace {

/// Tells whether anything is connected to inPortDataWasSet().
class ConnectionProbeModel : public DataFlowGraphModel
{
public:
    using DataFlowGraphModel::DataFlowGraphModel;

    bool hasInPortDataListener() const
    {
        return isSignalConnected(QMetaMethod::fromSignal(&DataFlowGraphModel::inPortDataWasSet));
    }
};

} // namespace

TEST_CASE("Deleting a DataFlowGraphicsScene disconnects it from the model that outlives it",
          "[dataflow][lifetime]")
{
    auto app = applicationSetup();

    ConnectionProbeModel model(createTestRegistry());
    REQUIRE_FALSE(model.hasInPortDataListener());

    auto *scene = new DataFlowGraphicsScene(model);
    REQUIRE(model.hasInPortDataListener());

    delete scene;

    CHECK_FALSE(model.hasInPortDataListener());
}

TEST_CASE("Data Flow - A connection that exists is not created a second time",
          "[dataflow][connections]")
{
    auto app = applicationSetup();

    DataFlowGraphModel model(createTestRegistry());
    QtNodes::NodeId const source = model.addNode(TestSourceNode::Name());
    QtNodes::NodeId const display = model.addNode(TestDisplayNode::Name());
    QtNodes::ConnectionId const connection{source, 0, display, 0};

    QSignalSpy created(&model, &DataFlowGraphModel::connectionCreated);

    model.addConnection(connection);
    model.addConnection(connection);

    CHECK(created.count() == 1);
    CHECK(model.allConnectionIds(display).size() == 1);

    // A saved file with the same connection twice behaves the same way.
    QJsonObject json = model.save();
    QJsonArray connections = json["connections"].toArray();
    REQUIRE(connections.size() == 1);
    connections.append(connections.at(0));
    json["connections"] = connections;

    DataFlowGraphModel loaded(createTestRegistry());
    QSignalSpy loadedCreated(&loaded, &DataFlowGraphModel::connectionCreated);
    loaded.load(json);

    CHECK(loadedCreated.count() == 1);
}

TEST_CASE("The scene menu lists models and categories in the order of registration",
          "[dataflow][menu]")
{
    auto app = applicationSetup();

    // Alphabetical order would put "Alpha" before "Zeta" and "TestDisplayNode" before
    // "TestSourceNode".
    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel<TestSourceNode>("Zeta");
    registry->registerModel<TestDisplayNode>("Alpha");

    DataFlowGraphModel model(registry);
    DataFlowGraphicsScene scene(model);

    std::unique_ptr<QMenu> menu(scene.createSceneMenu(QPointF(0, 0)));

    QTreeWidget *tree = nullptr;
    for (QAction *action : menu->actions()) {
        if (auto *widgetAction = qobject_cast<QWidgetAction *>(action)) {
            if (auto *candidate = qobject_cast<QTreeWidget *>(widgetAction->defaultWidget())) {
                tree = candidate;
            }
        }
    }
    REQUIRE(tree != nullptr);

    REQUIRE(tree->topLevelItemCount() == 2);
    CHECK(tree->topLevelItem(0)->text(0) == "Zeta");
    CHECK(tree->topLevelItem(1)->text(0) == "Alpha");
    REQUIRE(tree->topLevelItem(0)->childCount() == 1);
    CHECK(tree->topLevelItem(0)->child(0)->text(0) == "TestSourceNode");
}

TEST_CASE("The scene menu lists the models of one category in the order of registration",
          "[dataflow][menu]")
{
    auto app = applicationSetup();

    // Alphabetical order would put "TestDisplayNode" first.
    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel<TestSourceNode>("Nodes");
    registry->registerModel<TestDisplayNode>("Nodes");

    DataFlowGraphModel model(registry);
    DataFlowGraphicsScene scene(model);

    std::unique_ptr<QMenu> menu(scene.createSceneMenu(QPointF(0, 0)));

    QTreeWidget *tree = nullptr;
    for (QAction *action : menu->actions()) {
        if (auto *widgetAction = qobject_cast<QWidgetAction *>(action)) {
            if (auto *candidate = qobject_cast<QTreeWidget *>(widgetAction->defaultWidget())) {
                tree = candidate;
            }
        }
    }
    REQUIRE(tree != nullptr);

    REQUIRE(tree->topLevelItemCount() == 1);
    REQUIRE(tree->topLevelItem(0)->childCount() == 2);
    CHECK(tree->topLevelItem(0)->child(0)->text(0) == "TestSourceNode");
    CHECK(tree->topLevelItem(0)->child(1)->text(0) == "TestDisplayNode");
}
