#include "ApplicationSetup.hpp"
#include "TestGraphModel.hpp"
#include "UITestHelper.hpp"

#include <catch2/catch_all.hpp>

#include <QtNodes/ConnectionIdUtils>
#include <QtNodes/internal/AbstractConnectionPainter.hpp>
#include <QtNodes/internal/AbstractNodePainter.hpp>
#include <QtNodes/internal/BasicGraphicsScene.hpp>
#include <QtNodes/internal/ConnectionGraphicsObject.hpp>
#include <QtNodes/internal/GraphicsView.hpp>
#include <QtNodes/internal/NodeGraphicsObject.hpp>
#include <QtNodes/internal/StyleCollection.hpp>

#include <QImage>
#include <QPainter>
#include <QPixmap>
#include <QTest>

using QtNodes::AbstractConnectionPainter;
using QtNodes::AbstractNodePainter;
using QtNodes::BasicGraphicsScene;
using QtNodes::ConnectionGraphicsObject;
using QtNodes::ConnectionId;
using QtNodes::GraphicsView;
using QtNodes::NodeGraphicsObject;
using QtNodes::NodeId;
using QtNodes::NodeRole;

/// Custom node painter for testing
class TestNodePainter : public AbstractNodePainter
{
public:
    mutable int paintCallCount = 0;
    mutable NodeId lastPaintedNodeId = 0;

    void paint(QPainter *painter, NodeGraphicsObject &ngo) const override
    {
        paintCallCount++;
        lastPaintedNodeId = ngo.nodeId();

        // Simple paint implementation
        painter->setBrush(Qt::blue);
        painter->drawRect(0, 0, 100, 50);
    }
};

/// Custom connection painter for testing
class TestConnectionPainter : public AbstractConnectionPainter
{
public:
    mutable int paintCallCount = 0;

    void paint(QPainter *painter, ConnectionGraphicsObject const &cgo) const override
    {
        paintCallCount++;

        QPen pen(Qt::red, 2);
        painter->setPen(pen);
        painter->drawLine(cgo.endPoint(QtNodes::PortType::Out), cgo.endPoint(QtNodes::PortType::In));
    }

    QPainterPath getPainterStroke(ConnectionGraphicsObject const &cgo) const override
    {
        QPainterPath path;
        path.moveTo(cgo.endPoint(QtNodes::PortType::Out));
        path.lineTo(cgo.endPoint(QtNodes::PortType::In));

        QPainterPathStroker stroker;
        stroker.setWidth(10.0);
        return stroker.createStroke(path);
    }
};

TEST_CASE("Custom painters registration", "[painters]")
{
    auto app = applicationSetup();

    TestGraphModel model;
    BasicGraphicsScene scene(model);

    SECTION("Scene has default painters initially")
    {
        // Scene should have valid painters
        AbstractNodePainter &nodePainter = scene.nodePainter();
        AbstractConnectionPainter &connPainter = scene.connectionPainter();

        // Basic check that painters exist (won't crash)
        CHECK(&nodePainter != nullptr);
        CHECK(&connPainter != nullptr);
    }

    SECTION("Custom node painter can be registered")
    {
        auto customPainter = std::make_unique<TestNodePainter>();
        TestNodePainter *painterPtr = customPainter.get();

        scene.setNodePainter(std::move(customPainter));

        // Verify the painter was set
        AbstractNodePainter &currentPainter = scene.nodePainter();
        CHECK(&currentPainter == painterPtr);
    }

    SECTION("Custom connection painter can be registered")
    {
        auto customPainter = std::make_unique<TestConnectionPainter>();
        TestConnectionPainter *painterPtr = customPainter.get();

        scene.setConnectionPainter(std::move(customPainter));

        // Verify the painter was set
        AbstractConnectionPainter &currentPainter = scene.connectionPainter();
        CHECK(&currentPainter == painterPtr);
    }

    SECTION("Painter replacement")
    {
        auto painter1 = std::make_unique<TestNodePainter>();
        auto painter2 = std::make_unique<TestNodePainter>();
        TestNodePainter *ptr2 = painter2.get();

        scene.setNodePainter(std::move(painter1));
        scene.setNodePainter(std::move(painter2));

        // Second painter should be active
        AbstractNodePainter &currentPainter = scene.nodePainter();
        CHECK(&currentPainter == ptr2);
    }
}

TEST_CASE("Custom painter with scene operations", "[painters]")
{
    auto app = applicationSetup();

    auto model = std::make_shared<TestGraphModel>();
    BasicGraphicsScene scene(*model);

    auto customNodePainter = std::make_unique<TestNodePainter>();
    TestNodePainter *nodePainterPtr = customNodePainter.get();
    scene.setNodePainter(std::move(customNodePainter));

    SECTION("Custom painter persists after node creation and view operations")
    {
        GraphicsView view(&scene);
        view.resize(800, 600);
        view.show();
        REQUIRE(QTest::qWaitForWindowExposed(&view));

        NodeId nodeId = model->addNode("TestNode");
        model->setNodeData(nodeId, NodeRole::Position, QPointF(100, 100));

        QCoreApplication::processEvents();

        // Verify the node graphics object exists
        auto *ngo = scene.nodeGraphicsObject(nodeId);
        REQUIRE(ngo != nullptr);

        // Verify the custom painter is still set on the scene after all operations
        CHECK(&scene.nodePainter() == nodePainterPtr);
    }

    SECTION("Custom painter persists through multiple node lifecycle events")
    {
        // Create nodes
        NodeId node1 = model->addNode("TestNode1");
        NodeId node2 = model->addNode("TestNode2");
        model->setNodeData(node1, NodeRole::Position, QPointF(0, 0));
        model->setNodeData(node2, NodeRole::Position, QPointF(200, 0));

        QCoreApplication::processEvents();

        // Delete one node
        model->deleteNode(node1);

        QCoreApplication::processEvents();

        // Custom painter should still be set
        CHECK(&scene.nodePainter() == nodePainterPtr);
    }
}

namespace {

/// Draws a route that goes far below both ports.
class DetourConnectionPainter : public AbstractConnectionPainter
{
public:
    static QPainterPath route(ConnectionGraphicsObject const &cgo)
    {
        QPointF const out = cgo.endPoint(QtNodes::PortType::Out);
        QPointF const in = cgo.endPoint(QtNodes::PortType::In);
        qreal const bottom = qMax(out.y(), in.y()) + 500.0;

        QPainterPath path(out);
        path.lineTo(out.x(), bottom);
        path.lineTo(in.x(), bottom);
        path.lineTo(in);
        return path;
    }

    void paint(QPainter *painter, ConnectionGraphicsObject const &cgo) const override
    {
        painter->drawPath(route(cgo));
    }

    QPainterPath getPainterStroke(ConnectionGraphicsObject const &cgo) const override
    {
        QPainterPathStroker stroker;
        stroker.setWidth(10.0);
        return stroker.createStroke(route(cgo));
    }
};

} // namespace

TEST_CASE("The bounds of a connection contain the stroke of a custom painter", "[painters]")
{
    auto app = applicationSetup();

    TestGraphModel model;
    BasicGraphicsScene scene(model);
    scene.setConnectionPainter(std::make_unique<DetourConnectionPainter>());

    NodeId const source = model.addNode("Source");
    NodeId const target = model.addNode("Target");
    model.setNodeData(source, NodeRole::Position, QPointF(0, 0));
    model.setNodeData(target, NodeRole::Position, QPointF(300, 0));

    ConnectionId const connectionId{source, 0, target, 0};
    model.addConnection(connectionId);
    QCoreApplication::processEvents();

    auto *cgo = scene.connectionGraphicsObject(connectionId);
    REQUIRE(cgo != nullptr);

    QRectF const strokeRect = scene.connectionPainter().getPainterStroke(*cgo).boundingRect();
    CHECK(cgo->boundingRect().contains(strokeRect));
}

TEST_CASE("The bounds of a connection contain its hit area and lines for any style", "[painters]")
{
    auto app = applicationSetup();

    struct RestoreStyle
    {
        QtNodes::ConnectionStyle saved{QtNodes::StyleCollection::connectionStyle()};
        ~RestoreStyle() { QtNodes::StyleCollection::setConnectionStyle(saved); }
    } restore;

    // Distance from the curve that the item must cover.
    qreal reach = 11.0;

    SECTION("Small ports")
    {
        QtNodes::ConnectionStyle::setConnectionStyle(R"({"ConnectionStyle":{"PointDiameter":1}})");
    }
    SECTION("A wide line with its selection halo")
    {
        QtNodes::ConnectionStyle::setConnectionStyle(
            R"({"ConnectionStyle":{"PointDiameter":1,"LineWidth":24}})");
        reach = 24.0;
    }
    SECTION("A wide draft line")
    {
        QtNodes::ConnectionStyle::setConnectionStyle(
            R"({"ConnectionStyle":{"PointDiameter":1,"ConstructionLineWidth":32}})");
        reach = 16.0;
    }

    TestGraphModel model;
    BasicGraphicsScene scene(model);
    ConnectionId const id{model.addNode("Source"), 0, model.addNode("Target"), 0};
    model.addConnection(id);

    auto *cgo = scene.connectionGraphicsObject(id);
    REQUIRE(cgo != nullptr);

    // A straight connection has no slack from its control points.
    QPointF const out(0, 0);
    QPointF const in(300, 0);
    cgo->setEndPoint(QtNodes::PortType::Out, out);
    cgo->setEndPoint(QtNodes::PortType::In, in);

    QRectF const bounds = cgo->boundingRect();
    CHECK(bounds.contains(cgo->shape().boundingRect()));
    CHECK(bounds.contains(QRectF(out, in).adjusted(-reach, -reach, reach, reach)));
}

TEST_CASE("Replacing the connection painter repaints visible connections", "[painters]")
{
    auto app = applicationSetup();

    TestGraphModel model;
    BasicGraphicsScene scene(model);
    auto installPainter = [&scene] {
        auto painter = std::make_unique<TestConnectionPainter>();
        auto *ptr = painter.get();
        scene.setConnectionPainter(std::move(painter));
        return ptr;
    };

    auto *first = installPainter();
    NodeId const source = model.addNode("Source");
    NodeId const target = model.addNode("Target");
    model.setNodeData(target, NodeRole::Position, QPointF(300, 0));
    model.addConnection(ConnectionId{source, 0, target, 0});

    GraphicsView view(&scene);
    view.resize(800, 600);
    view.show();
    REQUIRE(QTest::qWaitForWindowExposed(&view));
    REQUIRE(QTest::qWaitFor([&] { return first->paintCallCount > 0; }));
    QCoreApplication::processEvents();

    auto *replacement = installPainter();
    CHECK(QTest::qWaitFor([&] { return replacement->paintCallCount > 0; }, 1000));
}

TEST_CASE("Replacing the connection painter updates the scene bounds", "[painters]")
{
    auto app = applicationSetup();

    TestGraphModel model;
    BasicGraphicsScene scene(model);
    NodeId const source = model.addNode("Source");
    ConnectionGraphicsObject *connection = nullptr;

    SECTION("Established connection")
    {
        NodeId const target = model.addNode("Target");
        model.setNodeData(target, NodeRole::Position, QPointF(300, 0));
        ConnectionId const id{source, 0, target, 0};
        model.addConnection(id);
        connection = scene.connectionGraphicsObject(id);
    }

    SECTION("Draft connection")
    {
        auto const id = QtNodes::makeIncompleteConnectionId(source, QtNodes::PortType::Out, 0);
        connection = scene.makeDraftConnection(id).get();
        connection->setEndPoint(QtNodes::PortType::In, QPointF(300, 0));
    }

    REQUIRE(connection != nullptr);
    QCoreApplication::processEvents();
    auto const route = DetourConnectionPainter::route(*connection);
    QPointF const detour = connection->mapToScene(route.pointAtPercent(0.5));
    REQUIRE_FALSE(scene.sceneRect().contains(detour));

    scene.setConnectionPainter(std::make_unique<DetourConnectionPainter>());
    QCoreApplication::processEvents();
    CHECK(scene.sceneRect().contains(detour));
    CHECK(scene.items(detour).contains(connection));
}
