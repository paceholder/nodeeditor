#include "ApplicationSetup.hpp"

#include <QtNodes/DataFlowGraphModel>
#include <QtNodes/NodeData>
#include <QtNodes/NodeDelegateModel>
#include <QtNodes/NodeDelegateModelRegistry>

#include <catch2/catch_all.hpp>

#include <memory>

using namespace QtNodes;

namespace {

class NumberData : public NodeData
{
public:
    NodeDataType type() const override { return {"number", "Number"}; }
};

class InvalidatingSource : public NodeDelegateModel
{
public:
    QString name() const override { return QStringLiteral("InvalidatingSource"); }
    QString caption() const override { return QStringLiteral("Source"); }
    unsigned int nPorts(PortType type) const override { return type == PortType::Out ? 1 : 0; }
    NodeDataType dataType(PortType, PortIndex) const override { return NumberData{}.type(); }
    void setInData(std::shared_ptr<NodeData>, PortIndex) override {}
    std::shared_ptr<NodeData> outData(PortIndex) override { return std::make_shared<NumberData>(); }
    QWidget *embeddedWidget() override { return nullptr; }
};

class RecordingSink : public NodeDelegateModel
{
public:
    QString name() const override { return QStringLiteral("RecordingSink"); }
    QString caption() const override { return QStringLiteral("Sink"); }
    unsigned int nPorts(PortType type) const override { return type == PortType::In ? 1 : 0; }
    NodeDataType dataType(PortType, PortIndex) const override { return NumberData{}.type(); }
    void setInData(std::shared_ptr<NodeData> data, PortIndex) override
    {
        received = data;
        ++calls;
    }
    std::shared_ptr<NodeData> outData(PortIndex) override { return nullptr; }
    QWidget *embeddedWidget() override { return nullptr; }

    std::shared_ptr<NodeData> received;
    int calls = 0;
};

} // namespace

TEST_CASE("dataInvalidated sends empty data to the inputs that are connected to the port",
          "[dataflow][invalidated]")
{
    auto app = applicationSetup();

    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel<InvalidatingSource>();
    registry->registerModel<RecordingSink>();
    DataFlowGraphModel model(registry);

    NodeId const source = model.addNode(QStringLiteral("InvalidatingSource"));
    NodeId const sink = model.addNode(QStringLiteral("RecordingSink"));
    model.addConnection(ConnectionId{source, 0, sink, 0});

    auto *sourceModel = model.delegateModel<InvalidatingSource>(source);
    auto *sinkModel = model.delegateModel<RecordingSink>(sink);

    Q_EMIT sourceModel->dataUpdated(0);
    REQUIRE(sinkModel->received != nullptr);

    int const callsBefore = sinkModel->calls;
    Q_EMIT sourceModel->dataInvalidated(0);

    CHECK(sinkModel->calls == callsBefore + 1);
    CHECK(sinkModel->received == nullptr);

    // Valid data flows again after an invalidation.
    Q_EMIT sourceModel->dataUpdated(0);
    CHECK(sinkModel->received != nullptr);
}
