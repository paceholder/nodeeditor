#include "ApplicationSetup.hpp"
#include "UITestHelper.hpp"

#include <QtNodes/BasicGraphicsScene>
#include <QtNodes/DataFlowGraphModel>
#include <QtNodes/DataFlowGraphicsScene>
#include <QtNodes/NodeDelegateModel>
#include <QtNodes/NodeDelegateModelRegistry>

#include <catch2/catch.hpp>

#include <QPointer>
#include <QWidget>

#include <memory>

using namespace QtNodes;

namespace {

class BoxModel : public NodeDelegateModel
{
public:
    BoxModel()
        : _box(new QWidget())
    {
        _box->setFixedSize(60, 40);
    }
    ~BoxModel() override { delete _box; }

    QString name() const override { return QStringLiteral("BoxModel"); }
    QString caption() const override { return QStringLiteral("Box"); }
    unsigned int nPorts(PortType) const override { return 0; }
    NodeDataType dataType(PortType, PortIndex) const override { return {}; }
    void setInData(std::shared_ptr<NodeData>, PortIndex) override {}
    std::shared_ptr<NodeData> outData(PortIndex) override { return nullptr; }
    QWidget *embeddedWidget() override { return _box; }

private:
    QPointer<QWidget> _box;
};

} // namespace

TEST_CASE("A widget taller than its node is not placed far below the node",
          "[ui][widget-position]")
{
    auto app = applicationSetup();

    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel<BoxModel>();
    DataFlowGraphModel model(registry);
    DataFlowGraphicsScene scene(model);

    NodeId const id = model.addNode(QStringLiteral("BoxModel"));
    UITestHelper::waitForUI();

    QWidget *box = model.delegateModel<BoxModel>(id)->embeddedWidget();
    REQUIRE(box != nullptr);

    for (Qt::Orientation orientation : {Qt::Horizontal, Qt::Vertical}) {
        scene.setOrientation(orientation);

        // The widget grows and the node is not recomputed yet.
        box->setFixedHeight(box->height() + 400);

        QPointF const pos = scene.nodeGeometry().widgetPosition(id);
        CAPTURE(orientation, pos.y());
        CHECK(std::abs(pos.y()) < 1000.0);
    }
}
