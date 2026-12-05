#include "ApplicationSetup.hpp"
#include "TestDelegateModels.hpp"

#include <QtNodes/BasicGraphicsScene>
#include <QtNodes/GraphicsView>
#include <QtNodes/DataFlowGraphModel>
#include <QtNodes/DefaultNodePainter>
#include <QtNodes/NodeDelegateModelRegistry>
#include <QtNodes/NodeStyle>
#include <QtNodes/internal/NodeGraphicsObject.hpp>

#include <catch2/catch.hpp>

#include <QImage>
#include <QLineEdit>
#include <QPainter>
#include <QTest>

using namespace QtNodes;

namespace {

/// A node whose text color is magenta, so the text pixels can be told from the rest.
class MagentaTextNode : public StubDelegateModel
{
public:
    explicit MagentaTextNode(bool captionVisible = true)
        : StubDelegateModel(QStringLiteral("MagentaTextNode"), QStringLiteral("Caption"))
        , _captionVisible(captionVisible)
    {
        NodeStyle style = nodeStyle();
        style.FontColor = QColor(255, 0, 255);
        style.ShadowEnabled = false;
        setNodeStyle(style);
    }

    bool captionVisible() const override { return _captionVisible; }

    bool labelEditable() const override { return true; }

private:
    bool _captionVisible;
};

bool isMagenta(QColor const &c)
{
    return c.red() > 128 && c.blue() > 128 && c.green() < 128;
}

} // namespace

TEST_CASE("The label rect is as large as the label text that the painter draws",
          "[graphics][label]")
{
    bool const vertical = GENERATE(false, true);
    CAPTURE(vertical);
    auto app = applicationSetup();

    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel([] { return std::make_unique<MagentaTextNode>(); }, "Test");
    DataFlowGraphModel model(registry);
    BasicGraphicsScene scene(model);
    scene.setOrientation(vertical ? Qt::Vertical : Qt::Horizontal);

    NodeId const id = model.addNode(QStringLiteral("MagentaTextNode"));
    QString const label = QStringLiteral("A label");
    model.setNodeData(id, NodeRole::Label, label);
    model.setNodeData(id, NodeRole::LabelVisible, true);

    // The geometry measures the text with the regular default font and integer metrics.
    QRectF const text = QFontMetrics(QFont()).boundingRect(label);

    CHECK(scene.nodeGeometry().labelRect(id).size() == text.size());
}

TEST_CASE("A node label is drawn inside the node, also when it is longer than the caption",
          "[graphics][label]")
{
    bool const vertical = GENERATE(false, true);
    QString const label = GENERATE(QStringLiteral("Hi"),
                                   QStringLiteral("A very long node label that is much wider than "
                                                  "the caption"));
    bool const captionVisible = GENERATE(true, false);
    CAPTURE(vertical, label, captionVisible);
    auto app = applicationSetup();

    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel(
        [captionVisible] { return std::make_unique<MagentaTextNode>(captionVisible); }, "Test");
    DataFlowGraphModel model(registry);
    BasicGraphicsScene scene(model);
    scene.setOrientation(vertical ? Qt::Vertical : Qt::Horizontal);

    NodeId const id = model.addNode(QStringLiteral("MagentaTextNode"));
    model.setNodeData(id, NodeRole::Label, label);
    model.setNodeData(id, NodeRole::LabelVisible, true);
    Q_EMIT model.nodeUpdated(id);

    auto *node = scene.nodeGraphicsObject(id);
    REQUIRE(node != nullptr);
    QSize const size = scene.nodeGeometry().size(id);

    int const margin = 400;
    QImage image(size.width() + 2 * margin, size.height() + 2 * margin, QImage::Format_ARGB32);
    image.fill(Qt::black);
    QPainter painter(&image);
    painter.translate(margin, margin);
    DefaultNodePainter nodePainter;
    nodePainter.drawNodeCaption(&painter, *node);
    nodePainter.drawNodeLabel(&painter, *node);
    painter.end();

    int inside = 0;
    int outside = 0;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            if (!isMagenta(image.pixelColor(x, y)))
                continue;
            bool const in = x >= margin && x < margin + size.width() && y >= margin
                            && y < margin + size.height();
            ++(in ? inside : outside);
        }
    }

    CHECK(inside > 0);
    CHECK(outside == 0);
}

TEST_CASE("A node label does not overlap the caption", "[graphics][label]")
{
    bool const vertical = GENERATE(false, true);
    CAPTURE(vertical);
    auto app = applicationSetup();

    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel([] { return std::make_unique<MagentaTextNode>(); }, "Test");
    DataFlowGraphModel model(registry);
    BasicGraphicsScene scene(model);
    scene.setOrientation(vertical ? Qt::Vertical : Qt::Horizontal);

    NodeId const id = model.addNode(QStringLiteral("MagentaTextNode"));
    // No letter of the label goes below the baseline, so its ink ends at the baseline.
    model.setNodeData(id, NodeRole::Label, QStringLiteral("HI"));
    model.setNodeData(id, NodeRole::LabelVisible, true);
    Q_EMIT model.nodeUpdated(id);

    auto *node = scene.nodeGraphicsObject(id);
    REQUIRE(node != nullptr);
    QSize const size = scene.nodeGeometry().size(id);

    // The vertical extent of the text that one paint function draws.
    auto const inkRows = [&](auto draw) {
        QImage image(size.width(), size.height(), QImage::Format_ARGB32);
        image.fill(Qt::black);
        QPainter painter(&image);
        draw(&painter);
        painter.end();

        int top = image.height();
        int bottom = -1;
        for (int y = 0; y < image.height(); ++y)
            for (int x = 0; x < image.width(); ++x)
                if (isMagenta(image.pixelColor(x, y))) {
                    top = std::min(top, y);
                    bottom = std::max(bottom, y);
                }
        return std::make_pair(top, bottom);
    };

    DefaultNodePainter nodePainter;
    auto const label = inkRows([&](QPainter *p) { nodePainter.drawNodeLabel(p, *node); });
    auto const caption = inkRows([&](QPainter *p) { nodePainter.drawNodeCaption(p, *node); });

    REQUIRE(label.second >= label.first);
    REQUIRE(caption.second >= caption.first);
    CHECK(label.second < caption.first);
}

namespace {

struct LabelFixture
{
    std::shared_ptr<NodeDelegateModelRegistry> registry = [] {
        auto r = std::make_shared<NodeDelegateModelRegistry>();
        r->registerModel([] { return std::make_unique<MagentaTextNode>(); }, "Test");
        return r;
    }();
    DataFlowGraphModel model{registry};
    BasicGraphicsScene scene{model};
    NodeId id;

    explicit LabelFixture(bool vertical)
    {
        scene.setOrientation(vertical ? Qt::Vertical : Qt::Horizontal);
        id = model.addNode(QStringLiteral("MagentaTextNode"));
        model.setNodeData(id, NodeRole::Label, QStringLiteral("HI"));
        model.setNodeData(id, NodeRole::LabelVisible, true);
        Q_EMIT model.nodeUpdated(id);
    }

    NodeGraphicsObject *node() { return scene.nodeGraphicsObject(id); }

    /// The box around the pixels of the label, in node coordinates.
    QRect labelInk()
    {
        QSize const size = scene.nodeGeometry().size(id);
        int const margin = 100;
        QImage image(size.width() + 2 * margin, size.height() + 2 * margin, QImage::Format_ARGB32);
        image.fill(Qt::black);
        QPainter painter(&image);
        painter.translate(margin, margin);
        DefaultNodePainter().drawNodeLabel(&painter, *node());
        painter.end();

        QRect ink;
        for (int y = 0; y < image.height(); ++y)
            for (int x = 0; x < image.width(); ++x)
                if (isMagenta(image.pixelColor(x, y)))
                    ink |= QRect(x - margin, y - margin, 1, 1);
        return ink;
    }
};

} // namespace

TEST_CASE("The label position is where the label is drawn", "[graphics][label]")
{
    bool const vertical = GENERATE(false, true);
    CAPTURE(vertical);
    auto app = applicationSetup();
    LabelFixture f(vertical);

    QRect const ink = f.labelInk();
    REQUIRE(ink.isValid());
    QPointF const position = f.scene.nodeGeometry().labelPosition(f.id);

    // The text starts at the position. The letters of the label stand on the baseline.
    CHECK(ink.left() == Approx(position.x()).margin(2.0));
    CHECK(ink.bottom() + 1 == Approx(position.y()).margin(1.0));
}

TEST_CASE("The label editor opens over the drawn label", "[graphics][label]")
{
    bool const vertical = GENERATE(false, true);
    CAPTURE(vertical);
    auto app = applicationSetup();
    LabelFixture f(vertical);

    GraphicsView view(&f.scene);
    view.resize(800, 600);
    view.show();
    REQUIRE(QTest::qWaitForWindowExposed(&view));
    view.setFocus();

    f.node()->setSelected(true);
    QTest::keyClick(&view, Qt::Key_F2);

    auto *edit = view.findChild<QLineEdit *>();
    REQUIRE(edit != nullptr);
    REQUIRE(edit->isVisible());

    QRect const ink = f.labelInk();
    REQUIRE(ink.isValid());
    QPoint const inkCenter = view.mapFromScene(f.node()->mapToScene(QRectF(ink).center()));
    QPoint const editCenter = edit->geometry().center();

    CHECK(editCenter.x() == Approx(inkCenter.x()).margin(4.0));
    CHECK(editCenter.y() == Approx(inkCenter.y()).margin(4.0));
}

TEST_CASE("A node makes room for an empty label only while its editor is open",
          "[graphics][label]")
{
    bool const vertical = GENERATE(false, true);
    CAPTURE(vertical);
    auto app = applicationSetup();
    LabelFixture f(vertical);

    // A delegate model shows its label by default. The label is empty.
    f.model.setNodeData(f.id, NodeRole::Label, QString());
    f.model.setNodeData(f.id, NodeRole::LabelVisible, true);
    Q_EMIT f.model.nodeUpdated(f.id);
    int const closedHeight = f.scene.nodeGeometry().size(f.id).height();
    QPointF const closedPort = f.scene.nodeGeometry().portPosition(f.id, QtNodes::PortType::In, 0);

    GraphicsView view(&f.scene);
    view.resize(800, 600);
    view.show();
    REQUIRE(QTest::qWaitForWindowExposed(&view));
    view.setFocus();

    f.node()->setSelected(true);
    QTest::keyClick(&view, Qt::Key_F2);
    auto *edit = view.findChild<QLineEdit *>();
    REQUIRE(edit != nullptr);
    REQUIRE(edit->isVisible());

    CHECK(f.scene.nodeGeometry().size(f.id).height() > closedHeight);

    // The editor sits in the new line and does not touch the top edge of the node.
    int const nodeTop = view.mapFromScene(f.node()->mapToScene(QPointF(0.0, 0.0))).y();
    CHECK(edit->geometry().top() >= nodeTop + 2);

    edit->clear();
    Q_EMIT edit->editingFinished();

    // The node looks as it did before the editor opened, also its ports.
    CHECK(f.scene.nodeGeometry().size(f.id).height() == closedHeight);
    CHECK(f.scene.nodeGeometry().portPosition(f.id, QtNodes::PortType::In, 0) == closedPort);
}
