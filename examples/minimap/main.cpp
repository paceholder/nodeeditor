#include "Minimap.hpp"

#include <QtNodes/DataFlowGraphModel>
#include <QtNodes/DataFlowGraphicsScene>
#include <QtNodes/NodeData>
#include <QtNodes/NodeDelegateModel>
#include <QtNodes/NodeDelegateModelRegistry>

#include <QtCore/QPointer>
#include <QtWidgets/QApplication>
#include <QtWidgets/QLineEdit>

#include <memory>
#include <vector>

using QtNodes::ConnectionId;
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

/// A node with an embedded line edit. The minimap shows it as a plain rectangle.
class StepModel : public NodeDelegateModel
{
public:
    ~StepModel() override { delete _edit; }

    QString caption() const override { return "Step"; }

    QString name() const override { return "Step"; }

    unsigned int nPorts(PortType) const override { return 2; }

    NodeDataType dataType(PortType, PortIndex) const override { return EmptyData().type(); }

    std::shared_ptr<NodeData> outData(PortIndex) override { return std::make_shared<EmptyData>(); }

    void setInData(std::shared_ptr<NodeData>, PortIndex) override {}

    QWidget *embeddedWidget() override
    {
        if (!_edit)
            _edit = new QLineEdit("value");
        return _edit;
    }

private:
    QPointer<QLineEdit> _edit;
};

/// Fills the model with columns of nodes. Each node is connected to the next column.
static void createGraph(DataFlowGraphModel &model)
{
    int const columns = 6;
    int const rows = 4;

    std::vector<NodeId> previous;
    for (int column = 0; column < columns; ++column) {
        std::vector<NodeId> current;
        for (int row = 0; row < rows; ++row) {
            NodeId const node = model.addNode("Step");
            model.setNodeData(node,
                              NodeRole::Position,
                              QPointF(column * 380, row * 220 + (column % 2) * 90));
            current.push_back(node);

            if (!previous.empty()) {
                model.addConnection(ConnectionId{previous[row], 0, node, 0});
                model.addConnection(ConnectionId{previous[(row + 1) % rows], 1, node, 1});
            }
        }
        previous = current;
    }
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel<StepModel>();

    DataFlowGraphModel model(registry);
    DataFlowGraphicsScene scene(model);
    createGraph(model);

    GraphicsView view(&scene);
    new Minimap(view);

    view.setWindowTitle("Minimap");
    view.resize(900, 600);
    view.show();

    // The view fits the whole graph when it is shown. Zoom in, so the frame is smaller than the
    // minimap.
    view.setupScale(1.0);
    view.centerOn(500, 350);

    return app.exec();
}
