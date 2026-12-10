#include "ApplicationSetup.hpp"

#include <QtNodes/DataFlowGraphModel>
#include <QtNodes/NodeData>
#include <QtNodes/NodeDelegateModel>
#include <QtNodes/NodeDelegateModelRegistry>

#include <QtCore/QCoreApplication>
#include <QtCore/QThread>

#include <catch2/catch_all.hpp>

#include <memory>
#include <thread>

using namespace QtNodes;

namespace {

class NumberData : public NodeData
{
public:
    NodeDataType type() const override { return {"number", "Number"}; }
};

class ThreadSource : public NodeDelegateModel
{
public:
    QString name() const override { return QStringLiteral("ThreadSource"); }
    QString caption() const override { return QStringLiteral("Source"); }
    unsigned int nPorts(PortType type) const override { return type == PortType::Out ? 1 : 0; }
    NodeDataType dataType(PortType, PortIndex) const override { return NumberData{}.type(); }
    void setInData(std::shared_ptr<NodeData>, PortIndex) override {}
    std::shared_ptr<NodeData> outData(PortIndex) override { return std::make_shared<NumberData>(); }
    QWidget *embeddedWidget() override { return nullptr; }
};

class ThreadSink : public NodeDelegateModel
{
public:
    QString name() const override { return QStringLiteral("ThreadSink"); }
    QString caption() const override { return QStringLiteral("Sink"); }
    unsigned int nPorts(PortType type) const override { return type == PortType::In ? 1 : 0; }
    NodeDataType dataType(PortType, PortIndex) const override { return NumberData{}.type(); }
    void setInData(std::shared_ptr<NodeData> data, PortIndex) override
    {
        received = data;
        thread = QThread::currentThread();
        ++calls;
    }
    std::shared_ptr<NodeData> outData(PortIndex) override { return nullptr; }
    QWidget *embeddedWidget() override { return nullptr; }

    std::shared_ptr<NodeData> received;
    QThread *thread = nullptr;
    int calls = 0;
};

} // namespace

TEST_CASE("Data that a delegate emits from a worker thread reaches the next node in the "
          "thread of the model",
          "[dataflow][thread]")
{
    auto app = applicationSetup();

    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel<ThreadSource>();
    registry->registerModel<ThreadSink>();
    DataFlowGraphModel model(registry);

    NodeId const source = model.addNode(QStringLiteral("ThreadSource"));
    NodeId const sink = model.addNode(QStringLiteral("ThreadSink"));
    model.addConnection(ConnectionId{source, 0, sink, 0});

    auto *sourceModel = model.delegateModel<ThreadSource>(source);
    auto *sinkModel = model.delegateModel<ThreadSink>(sink);

    SECTION("dataUpdated")
    {
        sinkModel->calls = 0;
        sinkModel->received = nullptr;

        std::thread worker([sourceModel] { Q_EMIT sourceModel->dataUpdated(0); });
        worker.join();

        // The call waits in the event queue of the model's thread.
        CHECK(sinkModel->calls == 0);

        QCoreApplication::processEvents();

        CHECK(sinkModel->calls == 1);
        CHECK(sinkModel->received != nullptr);
        CHECK(sinkModel->thread == model.thread());
    }

    SECTION("dataInvalidated")
    {
        REQUIRE(sinkModel->received != nullptr);
        sinkModel->calls = 0;

        std::thread worker([sourceModel] { Q_EMIT sourceModel->dataInvalidated(0); });
        worker.join();

        CHECK(sinkModel->calls == 0);

        QCoreApplication::processEvents();

        CHECK(sinkModel->calls == 1);
        CHECK(sinkModel->received == nullptr);
        CHECK(sinkModel->thread == model.thread());
    }
}

TEST_CASE("Data that a delegate emits in the thread of the model reaches the next node at once",
          "[dataflow][thread]")
{
    auto app = applicationSetup();

    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel<ThreadSource>();
    registry->registerModel<ThreadSink>();
    DataFlowGraphModel model(registry);

    NodeId const source = model.addNode(QStringLiteral("ThreadSource"));
    NodeId const sink = model.addNode(QStringLiteral("ThreadSink"));
    model.addConnection(ConnectionId{source, 0, sink, 0});

    auto *sourceModel = model.delegateModel<ThreadSource>(source);
    auto *sinkModel = model.delegateModel<ThreadSink>(sink);
    sinkModel->calls = 0;

    Q_EMIT sourceModel->dataUpdated(0);

    // No event loop turn: propagation in one thread stays synchronous.
    CHECK(sinkModel->calls == 1);
    CHECK(sinkModel->thread == QThread::currentThread());
}
