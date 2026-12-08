#include <QtNodes/DataFlowGraphModel>
#include <QtNodes/DataFlowGraphicsScene>
#include <QtNodes/GraphicsView>
#include <QtNodes/NodeData>
#include <QtNodes/NodeDelegateModel>
#include <QtNodes/NodeDelegateModelRegistry>

#include <QtWidgets/QApplication>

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

class EmptyData : public NodeData
{
public:
    NodeDataType type() const override { return {"empty", "Empty"}; }
};

/// A node with three inputs and three outputs. The middle port on each side is not visible. It
/// keeps its place in the layout, is not drawn and takes no connection.
class ThreePortsModel : public NodeDelegateModel
{
public:
    QString caption() const override { return "Three ports"; }

    QString name() const override { return "ThreePorts"; }

    unsigned int nPorts(PortType) const override { return 3; }

    NodeDataType dataType(PortType, PortIndex) const override { return EmptyData().type(); }

    std::shared_ptr<NodeData> outData(PortIndex) override { return std::make_shared<EmptyData>(); }

    void setInData(std::shared_ptr<NodeData>, PortIndex) override {}

    QWidget *embeddedWidget() override { return nullptr; }

    bool portCaptionVisible(PortType, PortIndex) const override { return true; }

    QString portCaption(PortType type, PortIndex index) const override
    {
        return QString(type == PortType::In ? "in" : "out") + QString::number(index);
    }

    bool portVisible(PortType, PortIndex index) const override { return index != 1; }
};

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel<ThreePortsModel>("Hidden ports");

    DataFlowGraphModel dataFlowGraphModel(registry);
    DataFlowGraphicsScene scene(dataFlowGraphModel);

    NodeId const left = dataFlowGraphModel.addNode("ThreePorts");
    NodeId const right = dataFlowGraphModel.addNode("ThreePorts");
    dataFlowGraphModel.setNodeData(left, NodeRole::Position, QPointF(0, 0));
    dataFlowGraphModel.setNodeData(right, NodeRole::Position, QPointF(300, 40));

    GraphicsView view(&scene);

    view.setWindowTitle("Hidden ports");
    view.resize(800, 500);
    view.show();

    return app.exec();
}
