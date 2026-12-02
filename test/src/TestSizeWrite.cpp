#include "ApplicationSetup.hpp"
#include "TestGraphModel.hpp"

#include <QtNodes/BasicGraphicsScene>
#include <QtNodes/internal/AbstractNodeGeometry.hpp>

#include <catch2/catch.hpp>

#include <algorithm>

using QtNodes::BasicGraphicsScene;
using QtNodes::NodeId;
using QtNodes::NodeRole;

namespace {

/// Counts the writes of the Size role. It can emit nodeUpdated on such a write, with a depth cap
/// so that a loop ends the test with a failed check and not with a stack overflow.
class SizeWritingModel : public TestGraphModel
{
public:
    bool setNodeData(NodeId nodeId, NodeRole role, QVariant value) override
    {
        bool const result = TestGraphModel::setNodeData(nodeId, role, value);

        if (role != NodeRole::Size)
            return result;

        ++sizeWrites;

        if (emitOnSizeWrite && depth < maxDepth) {
            ++depth;
            deepest = std::max(deepest, depth);
            Q_EMIT nodeUpdated(nodeId);
            --depth;
        }

        return result;
    }

    bool emitOnSizeWrite = false;
    int sizeWrites = 0;
    int deepest = 0;

private:
    int depth = 0;
    int const maxDepth = 50;
};

} // namespace

TEST_CASE("A recompute that does not change the size writes no size", "[graphics][size]")
{
    auto app = applicationSetup();
    SizeWritingModel model;
    BasicGraphicsScene scene(model);

    NodeId const id = model.addNode("TestNode");
    CHECK(model.sizeWrites == 1);

    model.sizeWrites = 0;
    Q_EMIT model.nodeUpdated(id);
    Q_EMIT model.nodeUpdated(id);

    CHECK(model.sizeWrites == 0);
}

TEST_CASE("A model that emits nodeUpdated when the size is written does not start a loop",
          "[graphics][size]")
{
    auto app = applicationSetup();
    SizeWritingModel model;
    model.emitOnSizeWrite = true;
    BasicGraphicsScene scene(model);

    NodeId const id = model.addNode("TestNode");
    model.setNodeData(id, NodeRole::Caption, QString(40, 'W'));

    CHECK(model.deepest < 5);
    CHECK(scene.nodeGeometry().size(id).width() > 0);
}
