#include "ApplicationSetup.hpp"

#include <QtNodes/BasicGraphicsScene>
#include <QtNodes/DataFlowGraphModel>
#include <QtNodes/NodeDelegateModel>
#include <QtNodes/NodeDelegateModelRegistry>

#include <catch2/catch_all.hpp>

#include <QLineEdit>
#include <QPointer>

#include <memory>

using namespace QtNodes;
using Catch::Approx;

namespace {

class WidgetNode : public NodeDelegateModel
{
public:
    explicit WidgetNode(bool expanding = false)
        : _edit(new QLineEdit(QStringLiteral("abc")))
    {
        _edit->setFixedSize(120, 30);
        if (expanding)
            _edit->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    }
    ~WidgetNode() override { delete _edit; }

    QString name() const override { return QStringLiteral("WidgetNode"); }
    QString caption() const override { return QStringLiteral("Caption"); }
    unsigned int nPorts(PortType) const override { return 1; }
    NodeDataType dataType(PortType, PortIndex) const override { return {"t", "t"}; }
    void setInData(std::shared_ptr<NodeData>, PortIndex) override {}
    std::shared_ptr<NodeData> outData(PortIndex) override { return nullptr; }
    QWidget *embeddedWidget() override { return _edit; }

private:
    QPointer<QLineEdit> _edit;
};

} // namespace

TEST_CASE("In the vertical layout the widget is centered and sits below the caption",
          "[graphics][geometry]")
{
    bool const expanding = GENERATE(false, true);
    CAPTURE(expanding);
    auto app = applicationSetup();

    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel([expanding] { return std::make_unique<WidgetNode>(expanding); }, "Test");
    DataFlowGraphModel model(registry);
    BasicGraphicsScene scene(model);
    scene.setOrientation(Qt::Vertical);

    NodeId const id = model.addNode(QStringLiteral("WidgetNode"));
    auto &geometry = scene.nodeGeometry();
    QSize const size = geometry.size(id);
    QWidget *w = model.delegateModel<WidgetNode>(id)->embeddedWidget();
    REQUIRE(w != nullptr);

    QPointF const pos = geometry.widgetPosition(id);
    QPointF const caption = geometry.captionPosition(id);

    CHECK(pos.x() == Approx((size.width() - w->width()) / 2.0));
    // The caption position is the bottom of the caption text.
    CHECK(pos.y() >= caption.y());
    CHECK(pos.y() + w->height() <= size.height());
}

TEST_CASE("In the vertical layout a resized widget stays inside the node and centered",
          "[graphics][geometry]")
{
    int const newWidth = GENERATE(40, 120, 400);
    CAPTURE(newWidth);
    auto app = applicationSetup();

    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel<WidgetNode>();
    DataFlowGraphModel model(registry);
    BasicGraphicsScene scene(model);
    scene.setOrientation(Qt::Vertical);

    NodeId const id = model.addNode(QStringLiteral("WidgetNode"));
    QWidget *w = model.delegateModel<WidgetNode>(id)->embeddedWidget();
    REQUIRE(w != nullptr);

    // The node is created. Then the widget is resized, as a widget does after a data change.
    w->setFixedSize(newWidth, 30);
    Q_EMIT model.nodeUpdated(id);

    auto &geometry = scene.nodeGeometry();
    geometry.recomputeSize(id);
    QSize const size = geometry.size(id);
    QPointF const pos = geometry.widgetPosition(id);

    CHECK(size.width() >= w->width());
    CHECK(pos.x() >= 0.0);
    CHECK(pos.x() + w->width() <= size.width());
    CHECK(pos.x() == Approx((size.width() - w->width()) / 2.0));
}
