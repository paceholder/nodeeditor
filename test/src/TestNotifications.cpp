#include "ApplicationSetup.hpp"
#include "TestGraphModel.hpp"
#include "UITestHelper.hpp"

#include <QtNodes/BasicGraphicsScene>
#include <QtNodes/GraphicsView>
#include <QtNodes/internal/ConnectionGraphicsObject.hpp>

#include <catch2/catch_all.hpp>

#include <QSignalSpy>

using QtNodes::BasicGraphicsScene;
using QtNodes::ConnectionId;
using QtNodes::GraphicsView;
using QtNodes::NodeId;
using QtNodes::NodeRole;
using QtNodes::PortType;

Q_DECLARE_METATYPE(QtNodes::ConnectionId)

namespace {

struct SceneWithConnection
{
    SceneWithConnection()
        : scene(model)
        , view(&scene)
    {
        qRegisterMetaType<QtNodes::ConnectionId>("ConnectionId");

        view.resize(1000, 600);
        view.show();
        REQUIRE(QTest::qWaitForWindowExposed(&view));

        NodeId const a = model.addNode("TestNode");
        NodeId const b = model.addNode("TestNode");
        model.setNodeData(b, NodeRole::Position, QPointF(600, 0));
        connection = ConnectionId{a, 0, b, 0};
        model.addConnection(connection);
        UITestHelper::waitForUI();

        auto *cgo = scene.connectionGraphicsObject(connection);
        REQUIRE(cgo != nullptr);
        QPointF const out = cgo->mapToScene(cgo->endPoint(PortType::Out));
        QPointF const in = cgo->mapToScene(cgo->endPoint(PortType::In));
        middle = (out + in) / 2.0;
        REQUIRE(scene.itemAt(middle, view.transform()) == cgo);
    }

    TestGraphModel model;
    BasicGraphicsScene scene;
    GraphicsView view;
    ConnectionId connection;
    QPointF middle;
};

} // namespace

TEST_CASE("A click on a connection emits connectionSelected once", "[graphics][signals]")
{
    auto app = applicationSetup();
    SceneWithConnection f;
    QSignalSpy spy(&f.scene, &BasicGraphicsScene::connectionSelected);

    UITestHelper::simulateMousePress(&f.view, f.middle);
    UITestHelper::simulateMouseRelease(&f.view, f.middle);

    REQUIRE(spy.count() == 1);
    CHECK(spy.at(0).at(0).value<ConnectionId>() == f.connection);
    CHECK(f.scene.connectionGraphicsObject(f.connection)->isSelected());
}

TEST_CASE("A double click on a connection emits connectionDoubleClicked once",
          "[graphics][signals]")
{
    auto app = applicationSetup();
    SceneWithConnection f;
    QSignalSpy spy(&f.scene, &BasicGraphicsScene::connectionDoubleClicked);

    UITestHelper::simulateMousePress(&f.view, f.middle);
    UITestHelper::simulateMouseRelease(&f.view, f.middle);

    QPoint const viewPos = f.view.mapFromScene(f.middle);
    QMouseEvent doubleClick(QEvent::MouseButtonDblClick,
                            viewPos,
                            f.view.viewport()->mapToGlobal(viewPos),
                            Qt::LeftButton,
                            Qt::LeftButton,
                            Qt::NoModifier);
    QApplication::sendEvent(f.view.viewport(), &doubleClick);
    UITestHelper::simulateMouseRelease(&f.view, f.middle);

    REQUIRE(spy.count() == 1);
    CHECK(spy.at(0).at(0).value<ConnectionId>() == f.connection);
}
