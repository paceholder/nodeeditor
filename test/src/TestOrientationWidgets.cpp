#include "ApplicationSetup.hpp"
#include "UITestHelper.hpp"

#include <QtNodes/BasicGraphicsScene>
#include <QtNodes/DataFlowGraphModel>
#include <QtNodes/DataFlowGraphicsScene>
#include <QtNodes/GraphicsView>
#include <QtNodes/NodeDelegateModel>
#include <QtNodes/NodeDelegateModelRegistry>

#include <catch2/catch_all.hpp>

#include <QLineEdit>
#include <QPointer>

#include <memory>

using namespace QtNodes;

namespace {

class EditModel : public NodeDelegateModel
{
public:
    EditModel()
        : _edit(new QLineEdit(QStringLiteral("abc")))
    {}
    ~EditModel() override { delete _edit; }

    QString name() const override { return QStringLiteral("EditModel"); }
    QString caption() const override { return QStringLiteral("Edit"); }
    unsigned int nPorts(PortType) const override { return 0; }
    NodeDataType dataType(PortType, PortIndex) const override { return {}; }
    void setInData(std::shared_ptr<NodeData>, PortIndex) override {}
    std::shared_ptr<NodeData> outData(PortIndex) override { return nullptr; }
    QWidget *embeddedWidget() override { return _edit; }

private:
    QPointer<QLineEdit> _edit;
};

} // namespace

TEST_CASE("The embedded widget survives a change of the scene orientation", "[ui][orientation]")
{
    auto app = applicationSetup();

    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel<EditModel>();
    DataFlowGraphModel model(registry);
    DataFlowGraphicsScene scene(model);
    GraphicsView view(&scene);
    view.show();
    REQUIRE(QTest::qWaitForWindowExposed(&view));

    NodeId const id = model.addNode(QStringLiteral("EditModel"));
    UITestHelper::waitForUI();

    auto *model0 = model.delegateModel<EditModel>(id);
    QWidget *edit = model0->embeddedWidget();
    REQUIRE(edit != nullptr);
    static_cast<QLineEdit *>(edit)->setText(QStringLiteral("typed"));

    scene.setOrientation(Qt::Vertical);
    UITestHelper::waitForUI();

    QWidget *after = model0->embeddedWidget();
    REQUIRE(after != nullptr);
    CHECK(static_cast<QLineEdit *>(after)->text() == QStringLiteral("typed"));
    CHECK(after->graphicsProxyWidget() != nullptr);
}

TEST_CASE("A change of the scene orientation keeps the groups and the selected nodes",
          "[ui][orientation]")
{
    auto app = applicationSetup();

    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel<EditModel>();
    DataFlowGraphModel model(registry);
    DataFlowGraphicsScene scene(model);
    scene.setGroupingEnabled(true);

    NodeId const a = model.addNode(QStringLiteral("EditModel"));
    NodeId const b = model.addNode(QStringLiteral("EditModel"));
    std::vector<NodeGraphicsObject *> nodes{scene.nodeGraphicsObject(a),
                                            scene.nodeGraphicsObject(b)};
    REQUIRE(scene.createGroup(nodes, QStringLiteral("Pair")).lock());
    NodeId const c = model.addNode(QStringLiteral("EditModel"));
    scene.nodeGraphicsObject(c)->setSelected(true);
    REQUIRE(scene.nodeGraphicsObject(c)->isSelected());

    scene.setOrientation(Qt::Vertical);

    CHECK(scene.groups().size() == 1);
    CHECK(scene.nodeGraphicsObject(a) == nodes[0]);
    CHECK(scene.nodeGraphicsObject(c)->isSelected());
}
