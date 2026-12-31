#include "ApplicationSetup.hpp"
#include "UITestHelper.hpp"
#include "TestDataFlowNodes.hpp"

#include <QtNodes/DataFlowGraphModel>
#include <QtNodes/DataFlowGraphicsScene>
#include <QtNodes/GraphicsView>
#include <QtNodes/NodeDelegateModelRegistry>
#include <QtNodes/internal/NodeGraphicsObject.hpp>

#include <catch2/catch_all.hpp>

#include <QGraphicsProxyWidget>

using QtNodes::DataFlowGraphicsScene;
using QtNodes::DataFlowGraphModel;
using QtNodes::GraphicsView;
using QtNodes::NodeDelegateModelRegistry;
using QtNodes::NodeGraphicsObject;

using QtNodes::NodeDelegateModel;
using QtNodes::NodeGraphicsObject;
using QtNodes::NodeId;
using QtNodes::NodeRole;
using QtNodes::PortIndex;
using QtNodes::PortType;
using QtNodes::NodeData;

std::shared_ptr<NodeDelegateModelRegistry> createRegistry()
{
    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel<TestSpinBoxNode>();
    return registry;
}

TEST_CASE("Scroll over widget with mouse wheel", "[ui][wheel-event]")
{
    auto app = applicationSetup();

    auto registry = createRegistry();
    DataFlowGraphModel model(registry);
    DataFlowGraphicsScene scene(model);
    GraphicsView view(&scene);

    view.resize(800, 600);
    view.show();
    REQUIRE(QTest::qWaitForWindowExposed(&view));
    UITestHelper::waitForUI();

    SECTION("Wheel event over a proxy widget using mouse wheel")
    {
        // Create a node for reference
        NodeId nodeId = model.addNode("TestSpinBoxNode");
        model.setNodeData(nodeId, NodeRole::Position, QPointF(0, 0));
        UITestHelper::waitForUI();

        // Get initial transform
        QTransform initialTransform = view.transform();

        // Get initial value of the spin box
        auto *node = model.delegateModel<TestSpinBoxNode>(nodeId);
        REQUIRE(node != nullptr);
        std::shared_ptr<NodeData> outData = node->outData(0);
        REQUIRE(outData != nullptr);
        auto numberData = std::dynamic_pointer_cast<NumberData>(outData);
        REQUIRE(numberData != nullptr);
        int initialValue = numberData->number();
        REQUIRE(initialValue == 0); // Initial value of QSpinBox should be 0

        // Find the node's graphics object
        auto *nodeObj = scene.nodeGraphicsObject(nodeId);
        REQUIRE(nodeObj != nullptr);

        // Find the proxy widget within the item
        QList<QGraphicsItem *> hoveredItems = nodeObj->childItems();
        QPointF scenePos;
        for (QGraphicsItem *item : hoveredItems) {
            if (auto *proxyWidget = qgraphicsitem_cast<QGraphicsProxyWidget *>(item)) {
                REQUIRE(proxyWidget != nullptr);
                // Get the position of the proxy widget
                scenePos = proxyWidget->mapToScene(proxyWidget->boundingRect().center());
                break;
            }
        }

        // Simulate a wheel event at the position of the proxy widget
        UITestHelper::simulateWheelScroll(&view, scenePos, 120);

        // Get the new transform after the wheel event
        QTransform newTransform = view.transform(); // Scale should not change

        // Get new value of the spin box after the wheel event
        outData = node->outData(0);
        REQUIRE(outData != nullptr);
        numberData = std::dynamic_pointer_cast<NumberData>(outData);
        REQUIRE(numberData != nullptr);
        int newValue = numberData->number(); // Value should change
        
        // Check if transform changed (zoom occurred)
        CHECK(newTransform.m11() == initialTransform.m11()); // Scale should not change

        // Check that the value has changed due to the wheel event
        CHECK(initialValue != newValue); // Value should change
    }
}