#include "ApplicationSetup.hpp"
#include "UITestHelper.hpp"

#include <QtNodes/DataFlowGraphModel>
#include <QtNodes/DataFlowGraphicsScene>
#include <QtNodes/GraphicsView>
#include <QtNodes/NodeDelegateModelRegistry>

#include <catch2/catch_all.hpp>

#include <memory>

using QtNodes::DataFlowGraphicsScene;
using QtNodes::DataFlowGraphModel;
using QtNodes::GraphicsView;
using QtNodes::NodeDelegateModelRegistry;

TEST_CASE("A mouse press without Shift drags the view even if the Shift release was not seen",
          "[ui][drag-mode]")
{
    auto app = applicationSetup();

    DataFlowGraphModel model(std::make_shared<NodeDelegateModelRegistry>());
    DataFlowGraphicsScene scene(model);
    GraphicsView view(&scene);
    view.resize(800, 600);
    view.show();
    REQUIRE(QTest::qWaitForWindowExposed(&view));
    view.setFocus();

    QTest::keyPress(&view, Qt::Key_Shift);
    REQUIRE(view.dragMode() == QGraphicsView::RubberBandDrag);

    // The release goes to another widget, so the view never sees it.
    UITestHelper::simulateMousePress(&view, QPointF(0, 0));
    CHECK(view.dragMode() == QGraphicsView::ScrollHandDrag);
    UITestHelper::simulateMouseRelease(&view, QPointF(0, 0));
}
