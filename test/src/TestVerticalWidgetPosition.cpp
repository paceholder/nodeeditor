#include "ApplicationSetup.hpp"

#include <QtNodes/AbstractNodeGeometry>
#include <QtNodes/BasicGraphicsScene>
#include <QtNodes/DataFlowGraphModel>
#include <QtNodes/NodeDelegateModel>
#include <QtNodes/NodeDelegateModelRegistry>

#include <catch2/catch_all.hpp>

#include <QFont>
#include <QFontMetrics>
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
    QString portCaption(PortType, PortIndex) const override { return QStringLiteral("port"); }
    bool portCaptionVisible(PortType, PortIndex) const override { return true; }
    bool labelEditable() const override { return true; }
    void setInData(std::shared_ptr<NodeData>, PortIndex) override {}
    std::shared_ptr<NodeData> outData(PortIndex) override { return nullptr; }
    QWidget *embeddedWidget() override { return _edit; }

private:
    QPointer<QLineEdit> _edit;
};

// captionPosition() is the baseline of the caption. The widget starts below its descent and a gap.
double captionBottomOf(AbstractNodeGeometry &geometry, NodeId id)
{
    QFont boldFont;
    boldFont.setBold(true);
    return geometry.captionPosition(id).y() + QFontMetrics(boldFont).descent()
           + geometry.getPortSpacing() / 2.0;
}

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
    double const captionBottom = captionBottomOf(geometry, id);

    CHECK(pos.x() == Approx((size.width() - w->width()) / 2.0));
    CHECK(pos.y() >= captionBottom);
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

TEST_CASE("In the vertical layout the widget fits between the caption and the out port captions",
          "[graphics][geometry]")
{
    bool const expanding = GENERATE(false, true);
    bool const label = GENERATE(false, true);
    CAPTURE(expanding, label);
    auto app = applicationSetup();

    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel([expanding] { return std::make_unique<WidgetNode>(expanding); }, "Test");
    DataFlowGraphModel model(registry);
    BasicGraphicsScene scene(model);
    scene.setOrientation(Qt::Vertical);

    NodeId const id = model.addNode(QStringLiteral("WidgetNode"));
    if (label) {
        model.setNodeData(id, NodeRole::Label, QStringLiteral("Label"));
        model.setNodeData(id, NodeRole::LabelVisible, true);
        Q_EMIT model.nodeUpdated(id);
    }

    auto &geometry = scene.nodeGeometry();
    QSize const size = geometry.size(id);
    QWidget *w = model.delegateModel<WidgetNode>(id)->embeddedWidget();
    QPointF const pos = geometry.widgetPosition(id);
    double const captionBottom = captionBottomOf(geometry, id);

    CHECK(pos.y() >= captionBottom);
    CHECK(pos.y() + w->height() <= size.height());
    if (!expanding) {
        // The node reserves the widget height, so the widget starts right below the caption.
        CHECK(pos.y() == Approx(captionBottom));
    }
}

TEST_CASE("In the vertical layout a fixed widget is centered in extra vertical space",
          "[graphics][geometry]")
{
    auto app = applicationSetup();

    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel<WidgetNode>();
    DataFlowGraphModel model(registry);
    BasicGraphicsScene scene(model);
    scene.setOrientation(Qt::Vertical);

    NodeId const id = model.addNode(QStringLiteral("WidgetNode"));
    auto &geometry = scene.nodeGeometry();
    QSize const size = geometry.size(id);
    double const top = captionBottomOf(geometry, id);

    // Make the node 40 pixels taller. Half of that goes above the widget.
    model.setNodeData(id, NodeRole::Size, QSize(size.width(), size.height() + 40));

    CHECK(geometry.widgetPosition(id).y() == Approx(top + 20.0));
}

TEST_CASE(
    "In the vertical layout port captions keep the port spacing from the ports and the widget",
    "[graphics][geometry]")
{
    auto app = applicationSetup();

    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel<WidgetNode>();
    DataFlowGraphModel model(registry);
    BasicGraphicsScene scene(model);
    scene.setOrientation(Qt::Vertical);

    NodeId const id = model.addNode(QStringLiteral("WidgetNode"));
    auto &geometry = scene.nodeGeometry();
    QSize const size = geometry.size(id);
    QWidget *w = model.delegateModel<WidgetNode>(id)->embeddedWidget();
    QFontMetrics const metrics{QFont()};
    double const spacing = geometry.getPortSpacing();

    // The in-port caption starts one port spacing below the node edge.
    double const inTop = geometry.portTextPosition(id, PortType::In, 0).y() - metrics.ascent();
    CHECK(inTop == Approx(spacing));

    // The out-port caption ends one port spacing above the node edge.
    double const outBottom = geometry.portTextPosition(id, PortType::Out, 0).y()
                             + metrics.descent();
    CHECK(outBottom == Approx(size.height() - spacing));

    // The widget leaves one port spacing above the out-port caption.
    double const outTop = outBottom - metrics.height();
    CHECK(geometry.widgetPosition(id).y() + w->height() <= outTop - spacing + 1.0);
}

TEST_CASE("In the vertical layout a stale or empty node size does not move the widget far away",
          "[graphics][geometry]")
{
    int const height = GENERATE(0, 5);
    CAPTURE(height);
    auto app = applicationSetup();

    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel<WidgetNode>();
    DataFlowGraphModel model(registry);
    BasicGraphicsScene scene(model);
    scene.setOrientation(Qt::Vertical);

    NodeId const id = model.addNode(QStringLiteral("WidgetNode"));
    auto &geometry = scene.nodeGeometry();
    double const top = captionBottomOf(geometry, id);

    model.setNodeData(id, NodeRole::Size, QSize(0, height));

    double const y = geometry.widgetPosition(id).y();
    CHECK(y >= top);
    CHECK(y < top + 100.0);
}
