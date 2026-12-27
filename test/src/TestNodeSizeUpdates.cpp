#include "ApplicationSetup.hpp"
#include "TestDataFlowNodes.hpp"
#include "TestDelegateModels.hpp"

#include <catch2/catch_all.hpp>

#include <QtNodes/BasicGraphicsScene>
#include <QtNodes/ConnectionIdUtils>
#include <QtNodes/DataFlowGraphModel>
#include <QtNodes/DefaultHorizontalNodeGeometry>
#include <QtNodes/NodeDelegateModelRegistry>
#include <QtNodes/internal/ConnectionGraphicsObject.hpp>
#include <QtNodes/internal/NodeGraphicsObject.hpp>

#include <QGraphicsProxyWidget>
#include <QPointer>
#include <QSignalSpy>

using QtNodes::BasicGraphicsScene;
using QtNodes::DataFlowGraphModel;
using QtNodes::NodeDelegateModelRegistry;
using QtNodes::NodeId;
using QtNodes::NodeRole;
using QtNodes::PortIndex;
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

class FixedGeometry : public QtNodes::DefaultHorizontalNodeGeometry
{
public:
    using DefaultHorizontalNodeGeometry::DefaultHorizontalNodeGeometry;

    void recomputeSize(NodeId id) const override { storeSize(id, QSize(320, 180)); }
    QPointF widgetPosition(NodeId) const override { return QPointF(30, 60); }
    QPointF portPosition(NodeId, PortType type, PortIndex) const override
    {
        return QPointF(type == PortType::In ? 0 : 320, 90);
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

TEST_CASE("Replacing the node geometry lays out existing items in place", "[graphics][geometry]")
{
    auto app = applicationSetup();
    DataFlowGraphModel model(makeRegistry());
    NodeId const source = model.addNode("SizeReportingSource");
    NodeId const target = model.addNode("TestDisplayNode");
    model.setNodeData(target, NodeRole::Position, QPointF(500, 20));
    QtNodes::ConnectionId const id{source, 0, target, 0};
    model.addConnection(id);
    BasicGraphicsScene scene(model);

    auto *node = scene.nodeGraphicsObject(source);
    node->setSelected(true);
    auto *widget = model.delegateModel<SizeReportingSource>(source)->embeddedWidget();
    QPointer<QGraphicsProxyWidget> proxy = widget->graphicsProxyWidget();
    REQUIRE(proxy);
    auto const &draft = scene.makeDraftConnection(
        QtNodes::makeIncompleteConnectionId(source, PortType::Out, 0));
    QPointF const looseEnd = draft->mapToScene(draft->in());

    scene.setNodeGeometry(std::make_unique<FixedGeometry>(model));

    REQUIRE(scene.nodeGraphicsObject(source) == node);
    CHECK(node->isSelected());
    CHECK(sizeOf(model, source) == QSize(320, 180));
    CHECK(sizeOf(model, target) == QSize(320, 180));
    REQUIRE(proxy);
    CHECK(proxy->pos() == QPointF(30, 60));
    auto *connection = scene.connectionGraphicsObject(id);
    REQUIRE(connection);
    CHECK(connection->mapToScene(connection->out()) == QPointF(320, 90));
    CHECK(connection->mapToScene(connection->in()) == QPointF(500, 110));
    REQUIRE(draft);
    CHECK(draft->mapToScene(draft->out()) == QPointF(320, 90));
    CHECK(draft->mapToScene(draft->in()) == looseEnd);
}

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
