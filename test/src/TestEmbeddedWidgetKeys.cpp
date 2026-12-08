#include "ApplicationSetup.hpp"
#include "UITestHelper.hpp"

#include <QtNodes/BasicGraphicsScene>
#include <QtNodes/DataFlowGraphModel>
#include <QtNodes/DataFlowGraphicsScene>
#include <QtNodes/GraphicsView>
#include <QtNodes/NodeDelegateModel>
#include <QtNodes/NodeDelegateModelRegistry>

#include <catch2/catch_all.hpp>

#include <QGraphicsProxyWidget>
#include <QLineEdit>
#include <QPointer>

#include <memory>

using QtNodes::DataFlowGraphicsScene;
using QtNodes::DataFlowGraphModel;
using QtNodes::GraphicsView;
using QtNodes::NodeData;
using QtNodes::NodeDataType;
using QtNodes::NodeDelegateModel;
using QtNodes::NodeDelegateModelRegistry;
using QtNodes::NodeId;
using QtNodes::NodeRole;
using QtNodes::PortIndex;
using QtNodes::PortType;

namespace {

class LineEditModel : public NodeDelegateModel
{
public:
    LineEditModel()
        : _edit(new QLineEdit(QStringLiteral("abc")))
    {}

    ~LineEditModel() override { delete _edit; }

    QString name() const override { return QStringLiteral("LineEditModel"); }
    QString caption() const override { return QStringLiteral("Line"); }

    unsigned int nPorts(PortType) const override { return 0; }
    NodeDataType dataType(PortType, PortIndex) const override { return {}; }
    void setInData(std::shared_ptr<NodeData>, PortIndex) override {}
    std::shared_ptr<NodeData> outData(PortIndex) override { return nullptr; }

    QWidget *embeddedWidget() override { return _edit; }

private:
    QPointer<QLineEdit> _edit;
};

} // namespace

TEST_CASE("Backspace in an embedded line edit erases text and does not delete a selected node",
          "[ui][widget-keys]")
{
    auto app = applicationSetup();

    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel<LineEditModel>();

    DataFlowGraphModel model(registry);
    DataFlowGraphicsScene scene(model);
    GraphicsView view(&scene);
    view.resize(800, 600);
    view.show();
    REQUIRE(QTest::qWaitForWindowExposed(&view));

    NodeId const other = model.addNode(QStringLiteral("LineEditModel"));
    NodeId const edited = model.addNode(QStringLiteral("LineEditModel"));
    model.setNodeData(other, NodeRole::Position, QPointF(-300, 0));
    model.setNodeData(edited, NodeRole::Position, QPointF(100, 0));
    UITestHelper::waitForUI();

    // No style is loaded in tests, so the default opacity is 0 and Qt would
    // skip the nodes when hit-testing the simulated mouse events.
    scene.nodeGraphicsObject(other)->setOpacity(1.0);
    scene.nodeGraphicsObject(edited)->setOpacity(1.0);

    auto *edit = qobject_cast<QLineEdit *>(model.delegateModel<LineEditModel>(edited)
                                               ->embeddedWidget());
    REQUIRE(edit != nullptr);

    scene.nodeGraphicsObject(other)->setSelected(true);

    QGraphicsProxyWidget *proxy = edit->graphicsProxyWidget();
    REQUIRE(proxy != nullptr);
    QPointF const target = proxy->mapToScene(proxy->boundingRect().center());

    UITestHelper::simulateMousePress(&view, target);
    UITestHelper::simulateMouseRelease(&view, target);
    UITestHelper::waitForUI();

    QTest::keyClick(&view, Qt::Key_Backspace);
    UITestHelper::waitForUI();

    CHECK(edit->text() == QStringLiteral("ab"));
    CHECK(model.allNodeIds().size() == 2);
}
