#include "ApplicationSetup.hpp"
#include "UITestHelper.hpp"

#include <QtNodes/AbstractConnectionPainter>
#include <QtNodes/AbstractNodePainter>
#include <QtNodes/DataFlowGraphModel>
#include <QtNodes/DataFlowGraphicsScene>
#include <QtNodes/Definitions>
#include <QtNodes/GraphicsView>
#include <QtNodes/NodeDelegateModel>
#include <QtNodes/NodeDelegateModelRegistry>

#include <catch2/catch_all.hpp>

#include <QImage>
#include <QPainterPath>
#include <QPointer>
#include <QWidget>

#include <memory>

using QtNodes::AbstractConnectionPainter;
using QtNodes::AbstractNodePainter;
using QtNodes::ConnectionGraphicsObject;
using QtNodes::ConnectionId;
using QtNodes::DataFlowGraphicsScene;
using QtNodes::DataFlowGraphModel;
using QtNodes::DetailLevel;
using QtNodes::GraphicsView;
using QtNodes::NodeData;
using QtNodes::NodeDataType;
using QtNodes::NodeDelegateModel;
using QtNodes::NodeDelegateModelRegistry;
using QtNodes::NodeGraphicsObject;
using QtNodes::NodeId;
using QtNodes::NodeRole;
using QtNodes::PortIndex;
using QtNodes::PortType;

namespace {

QColor const WidgetColor(255, 0, 255);

/// A node with an embedded widget of one color, so the widget is easy to find in a picture.
class ColorWidgetModel : public NodeDelegateModel
{
public:
    ~ColorWidgetModel() override { delete _widget; }

    QString name() const override { return QStringLiteral("ColorWidgetModel"); }
    QString caption() const override { return name(); }

    unsigned int nPorts(PortType) const override { return 1; }
    NodeDataType dataType(PortType, PortIndex) const override { return {"data", "Data"}; }
    void setInData(std::shared_ptr<NodeData>, PortIndex) override {}
    std::shared_ptr<NodeData> outData(PortIndex) override { return nullptr; }

    QWidget *embeddedWidget() override
    {
        if (!_widget) {
            _widget = new QWidget();
            _widget->setFixedSize(60, 40);
            QPalette palette;
            palette.setColor(QPalette::Window, WidgetColor);
            _widget->setPalette(palette);
            _widget->setAutoFillBackground(true);
        }
        return _widget;
    }

private:
    QPointer<QWidget> _widget;
};

class CountingNodePainter : public AbstractNodePainter
{
public:
    explicit CountingNodePainter(int &count)
        : _count(count)
    {}

    void paint(QPainter *, NodeGraphicsObject &) const override { ++_count; }

    void paintMinimal(QPainter *, NodeGraphicsObject const &) const override { ++minimalCount; }

    mutable int minimalCount = 0;

private:
    int &_count;
};

class CountingConnectionPainter : public AbstractConnectionPainter
{
public:
    explicit CountingConnectionPainter(int &count)
        : _count(count)
    {}

    void paint(QPainter *, ConnectionGraphicsObject const &) const override { ++_count; }

    QPainterPath getPainterStroke(ConnectionGraphicsObject const &) const override { return {}; }

private:
    int &_count;
};

QImage picture(GraphicsView &view)
{
    return view.viewport()->grab().toImage();
}

bool showsWidget(GraphicsView &view)
{
    QImage const image = picture(view);
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            if (image.pixelColor(x, y) == WidgetColor)
                return true;
        }
    }
    return false;
}

} // namespace

TEST_CASE("A view draws the scene at its own detail level", "[ui][detail-level]")
{
    auto app = applicationSetup();

    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel<ColorWidgetModel>();

    DataFlowGraphModel model(registry);
    DataFlowGraphicsScene scene(model);

    NodeId const left = model.addNode(QStringLiteral("ColorWidgetModel"));
    NodeId const right = model.addNode(QStringLiteral("ColorWidgetModel"));
    model.setNodeData(right, NodeRole::Position, QPointF(300, 50));
    model.addConnection(ConnectionId{left, 0, right, 0});

    // No style is loaded in tests, so the default opacity is 0 and Qt would skip the nodes.
    scene.nodeGraphicsObject(left)->setOpacity(1.0);
    scene.nodeGraphicsObject(right)->setOpacity(1.0);

    GraphicsView fullView(&scene);
    fullView.resize(700, 400);
    fullView.show();
    REQUIRE(QTest::qWaitForWindowExposed(&fullView));

    GraphicsView minimalView(&scene);
    minimalView.setDetailLevel(DetailLevel::Minimal);
    minimalView.resize(700, 400);
    minimalView.show();
    REQUIRE(QTest::qWaitForWindowExposed(&minimalView));

    SECTION("A view draws everything by default")
    {
        CHECK(fullView.detailLevel() == DetailLevel::Full);
        CHECK(showsWidget(fullView));
    }

    SECTION("A minimal view draws shapes but no embedded widget")
    {
        QImage empty(picture(minimalView).size(), QImage::Format_ARGB32);
        empty.fill(minimalView.backgroundBrush().color());

        CHECK_FALSE(showsWidget(minimalView));
        CHECK(picture(minimalView).convertToFormat(QImage::Format_ARGB32) != empty);
    }

    SECTION("A minimal view calls only the minimal function of the painters")
    {
        int nodePaints = 0;
        int connectionPaints = 0;
        auto nodePainter = std::make_unique<CountingNodePainter>(nodePaints);
        CountingNodePainter const &counting = *nodePainter;
        scene.setNodePainter(std::move(nodePainter));
        scene.setConnectionPainter(std::make_unique<CountingConnectionPainter>(connectionPaints));
        minimalView.setDetailLevel(DetailLevel::Minimal);

        picture(minimalView);
        CHECK(nodePaints == 0);
        CHECK(connectionPaints == 0);
        CHECK(counting.minimalCount == 2);
    }

    SECTION("A minimal view shows a node move")
    {
        QImage const before = picture(minimalView);

        model.setNodeData(left, NodeRole::Position, QPointF(0, 200));
        QCoreApplication::processEvents();

        CHECK(picture(minimalView) != before);
    }

    SECTION("A full view shows a node change also when a minimal view is painted first")
    {
        int nodePaints = 0;
        scene.setNodePainter(std::make_unique<CountingNodePainter>(nodePaints));
        scene.nodeGraphicsObject(left)->update();

        // Count only the painting of the full view.
        picture(minimalView);
        nodePaints = 0;

        picture(fullView);
        CHECK(nodePaints > 0);
    }

    SECTION("A minimal view does not change the picture of a full view")
    {
        QImage const before = picture(fullView);
        picture(minimalView);
        CHECK(picture(fullView) == before);
    }

    SECTION("The level can change back to full")
    {
        minimalView.setDetailLevel(DetailLevel::Full);
        CHECK(showsWidget(minimalView));
    }

    SECTION("The zoom does not change the level")
    {
        minimalView.setupScale(2.0);
        CHECK_FALSE(showsWidget(minimalView));
    }
}
