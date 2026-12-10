#include "ApplicationSetup.hpp"

#include <QtNodes/DataFlowGraphModel>
#include <QtNodes/NodeData>
#include <QtNodes/NodeDelegateModel>
#include <QtNodes/NodeDelegateModelRegistry>

#include <catch2/catch_all.hpp>

#include <map>
#include <memory>
#include <utility>

using namespace QtNodes;

// The recipe of the section "Running Nodes on Demand" in docs/guide/data-flow.rst. Keep the two
// in sync.

namespace {

class NumberData : public NodeData
{
public:
    explicit NumberData(int value)
        : _value(value)
    {}

    NodeDataType type() const override { return {"number", "Number"}; }

    int value() const { return _value; }

private:
    int _value;
};

int valueOf(std::shared_ptr<NodeData> const &data)
{
    auto number = std::dynamic_pointer_cast<NumberData>(data);
    return number ? number->value() : -1;
}

/// Base class of the nodes that wait for execute().
class HeavyNode : public NodeDelegateModel
{};

class SourceNode : public NodeDelegateModel
{
public:
    QString name() const override { return QStringLiteral("Source"); }
    QString caption() const override { return name(); }
    unsigned int nPorts(PortType type) const override { return type == PortType::Out ? 1 : 0; }
    NodeDataType dataType(PortType, PortIndex) const override { return {"number", "Number"}; }
    void setInData(std::shared_ptr<NodeData>, PortIndex) override {}
    std::shared_ptr<NodeData> outData(PortIndex) override
    {
        return std::make_shared<NumberData>(value);
    }
    QWidget *embeddedWidget() override { return nullptr; }

    void setValue(int v)
    {
        value = v;
        Q_EMIT dataUpdated(0);
    }

    int value = 0;
};

/// Passes its input on and counts how often it computes.
template<typename Base>
class PassNode : public Base
{
public:
    unsigned int nPorts(PortType) const override { return 1; }
    NodeDataType dataType(PortType, PortIndex) const override { return {"number", "Number"}; }
    void setInData(std::shared_ptr<NodeData> data, PortIndex) override
    {
        input = data;
        ++computed;
        this->setNodeProcessingStatus(NodeProcessingStatus::Updated);
        Q_EMIT this->dataUpdated(0);
    }
    std::shared_ptr<NodeData> outData(PortIndex) override { return input; }
    QWidget *embeddedWidget() override { return nullptr; }

    std::shared_ptr<NodeData> input;
    int computed = 0;
};

class SlowNode : public PassNode<HeavyNode>
{
public:
    QString name() const override { return QStringLiteral("Slow"); }
    QString caption() const override { return name(); }
};

class FastNode : public PassNode<NodeDelegateModel>
{
public:
    QString name() const override { return QStringLiteral("Fast"); }
    QString caption() const override { return name(); }
};

/// Holds the data for heavy nodes until execute().
class ExecutionModel : public DataFlowGraphModel
{
public:
    using DataFlowGraphModel::DataFlowGraphModel;

    bool setPortData(NodeId nodeId,
                     PortType portType,
                     PortIndex portIndex,
                     QVariant const &value,
                     PortRole role = PortRole::Data) override
    {
        auto *heavy = role == PortRole::Data && portType == PortType::In
                          ? delegateModel<HeavyNode>(nodeId)
                          : nullptr;

        if (heavy && !_executing) {
            _held[{nodeId, portIndex}] = value; // A newer value replaces the held one.
            heavy->setNodeProcessingStatus(NodeProcessingStatus::Pending);
            Q_EMIT heavy->requestNodeUpdate();
            return true;
        }

        if (heavy)
            _held.erase({nodeId, portIndex}); // This value is newer than the held one.

        return DataFlowGraphModel::setPortData(nodeId, portType, portIndex, value, role);
    }

    void execute()
    {
        _executing = true;
        while (!_held.empty()) {
            auto const it = _held.begin();
            auto const [nodeId, portIndex] = it->first;
            QVariant const value = it->second;
            _held.erase(it);
            DataFlowGraphModel::setPortData(nodeId, PortType::In, portIndex, value);
        }
        _executing = false;
    }

private:
    std::map<std::pair<NodeId, PortIndex>, QVariant> _held;
    bool _executing = false;
};

struct Graph
{
    Graph()
        : registry(std::make_shared<NodeDelegateModelRegistry>())
    {
        registry->registerModel<SourceNode>();
        registry->registerModel<SlowNode>();
        registry->registerModel<FastNode>();
    }

    std::shared_ptr<NodeDelegateModelRegistry> registry;
};

} // namespace

TEST_CASE("A DataFlowGraphModel subclass can hold data for heavy nodes until execute()",
          "[dataflow][propagation]")
{
    auto app = applicationSetup();
    Graph graph;
    ExecutionModel model(graph.registry);

    // source -> fast
    //        -> slow1 -> slow2
    NodeId const source = model.addNode(QStringLiteral("Source"));
    NodeId const fast = model.addNode(QStringLiteral("Fast"));
    NodeId const slow1 = model.addNode(QStringLiteral("Slow"));
    NodeId const slow2 = model.addNode(QStringLiteral("Slow"));
    model.addConnection(ConnectionId{source, 0, fast, 0});
    model.addConnection(ConnectionId{source, 0, slow1, 0});
    model.addConnection(ConnectionId{slow1, 0, slow2, 0});

    auto *sourceNode = model.delegateModel<SourceNode>(source);
    auto *fastNode = model.delegateModel<FastNode>(fast);
    auto *slowNode1 = model.delegateModel<SlowNode>(slow1);
    auto *slowNode2 = model.delegateModel<SlowNode>(slow2);

    model.execute();
    slowNode1->computed = 0;
    slowNode2->computed = 0;

    SECTION("A light node gets the data at once, a heavy node waits")
    {
        sourceNode->setValue(5);

        CHECK(valueOf(fastNode->input) == 5);
        CHECK(slowNode1->computed == 0);
        CHECK(slowNode1->processingStatus() == NodeProcessingStatus::Pending);
    }

    SECTION("execute() runs a chain of heavy nodes once, with the newest value")
    {
        sourceNode->setValue(1);
        sourceNode->setValue(2);
        sourceNode->setValue(3);
        model.execute();

        CHECK(slowNode1->computed == 1);
        CHECK(slowNode2->computed == 1);
        CHECK(valueOf(slowNode2->input) == 3);
        CHECK(slowNode2->processingStatus() == NodeProcessingStatus::Updated);
    }

    SECTION("A removed connection clears the input on execute()")
    {
        sourceNode->setValue(7);
        model.execute();
        REQUIRE(valueOf(slowNode2->input) == 7);

        model.deleteConnection(ConnectionId{slow1, 0, slow2, 0});
        CHECK(valueOf(slowNode2->input) == 7);

        model.execute();
        CHECK(slowNode2->input == nullptr);
    }

    SECTION("Held data for a deleted node is skipped")
    {
        sourceNode->setValue(9);
        model.deleteNode(slow2);

        model.execute();

        CHECK(valueOf(slowNode1->input) == 9);
    }

    SECTION("Pushing the data of a node again runs the nodes after it")
    {
        Q_EMIT slowNode1->dataUpdated(0);
        CHECK(slowNode2->computed == 0);

        model.execute();
        CHECK(slowNode2->computed == 1);
    }
}
