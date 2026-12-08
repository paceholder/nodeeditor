#include "ApplicationSetup.hpp"
#include "TestDataFlowNodes.hpp"
#include "TestDelegateModels.hpp"

#include <catch2/catch_all.hpp>

#include <QtNodes/BasicGraphicsScene>
#include <QtNodes/DataFlowGraphModel>
#include <QtNodes/NodeDelegateModelRegistry>

#include <QSignalSpy>

using QtNodes::BasicGraphicsScene;
using QtNodes::DataFlowGraphModel;
using QtNodes::NodeDelegateModelRegistry;
using QtNodes::NodeId;
using QtNodes::NodeRole;
using QtNodes::PortType;

namespace {

/// A delegate that adds and removes In ports at run time.
class DynamicInPorts : public StubDelegateModel
{
public:
    DynamicInPorts()
        : StubDelegateModel("DynamicInPorts", "Dynamic")
    {}

    unsigned int nPorts(PortType portType) const override
    {
        return portType == PortType::In ? _nIn : 1;
    }

    void addInPort()
    {
        Q_EMIT portsAboutToBeInserted(PortType::In, _nIn, _nIn);
        ++_nIn;
        Q_EMIT portsInserted();
    }

    void removeInPort()
    {
        Q_EMIT portsAboutToBeDeleted(PortType::In, _nIn - 1, _nIn - 1);
        --_nIn;
        Q_EMIT portsDeleted();
    }

private:
    unsigned int _nIn = 1;
};

/// A source node that reports the size change of its widget.
class SizeReportingSource : public TestSourceNode
{
public:
    static QString Name() { return "SizeReportingSource"; }
    QString name() const override { return Name(); }

    void growWidget()
    {
        embeddedWidget()->resize(embeddedWidget()->width() + 80, embeddedWidget()->height() + 60);
        Q_EMIT embeddedWidgetSizeUpdated();
    }
};

std::shared_ptr<NodeDelegateModelRegistry> makeRegistry()
{
    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel<TestDisplayNode>("Test");
    registry->registerModel<SizeReportingSource>("Test");
    registry->registerModel([] { return std::make_unique<DynamicInPorts>(); }, "Test");
    return registry;
}

QSize sizeOf(DataFlowGraphModel &model, NodeId id)
{
    return model.nodeData(id, NodeRole::Size).value<QSize>();
}

} // namespace

TEST_CASE("A node recomputes its size when its delegate inserts or deletes ports",
          "[graphics][dynamic-ports]")
{
    auto app = applicationSetup();
    DataFlowGraphModel model(makeRegistry());
    BasicGraphicsScene scene(model);

    NodeId const id = model.addNode("DynamicInPorts");
    auto *delegate = model.delegateModel<DynamicInPorts>(id);
    QSize const oneInPort = sizeOf(model, id);

    delegate->addInPort();
    QSize const twoInPorts = sizeOf(model, id);
    CHECK(twoInPorts.height() > oneInPort.height());

    // The size after the insert is the size that a full update computes.
    scene.onNodeUpdated(id);
    CHECK(sizeOf(model, id) == twoInPorts);

    delegate->removeInPort();
    CHECK(sizeOf(model, id) == oneInPort);
}

TEST_CASE("A node loaded with a visible label has the size of a fully updated node",
          "[graphics][serialization]")
{
    auto app = applicationSetup();
    auto registry = makeRegistry();

    DataFlowGraphModel source(registry);
    NodeId const id = source.addNode("TestDisplayNode");
    source.setNodeData(id, NodeRole::LabelVisible, true);
    source.setNodeData(id, NodeRole::Label, QString("A rather long label for this node"));
    QJsonObject const json = source.save();

    DataFlowGraphModel model(registry);
    BasicGraphicsScene scene(model);
    QSignalSpy updated(&model, &DataFlowGraphModel::nodeUpdated);

    model.load(json);

    // One update per loaded node, after the label and the delegate state are restored.
    CHECK(updated.count() == 1);

    NodeId const loaded = *model.allNodeIds().begin();
    QSize const afterLoad = sizeOf(model, loaded);
    scene.onNodeUpdated(loaded);
    CHECK(afterLoad == sizeOf(model, loaded));
}

TEST_CASE("embeddedWidgetSizeUpdated makes the node follow its widget, also after a load",
          "[graphics][widget]")
{
    auto app = applicationSetup();
    DataFlowGraphModel model(makeRegistry());
    BasicGraphicsScene scene(model);

    NodeId const created = model.addNode("SizeReportingSource");

    QJsonObject json = model.saveNode(created);
    json["id"] = static_cast<qint64>(created + 100);
    model.loadNode(json);
    NodeId const loaded = created + 100;

    for (NodeId const id : {created, loaded}) {
        QSize const before = sizeOf(model, id);
        model.delegateModel<SizeReportingSource>(id)->growWidget();
        QSize const after = sizeOf(model, id);
        CHECK(after.width() == before.width() + 80);
        CHECK(after.height() > before.height());
    }
}
